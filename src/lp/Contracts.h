#pragma once
// Permanent, one-time hunting contracts. Keep indices stable across releases.
enum { CT_ELITE=1,CT_BOSS=2,CT_NIGHT=4,CT_DAY=8,CT_PET=16,CT_CHAMP=32,
       CT_MYTHIC=64,CT_BOND=128,CT_COMBO=256,CT_SET=512,CT_TEMPER=1024 };
typedef struct { const wchar_t *title,*goal;unsigned flags,ring,count,gold; } HuntContract;
static const HuntContract contracts[]={
    {L"รอยเท้าหน้าประตู",L"กำจัดศัตรูในพื้นที่ใดก็ได้",0,0,10,35},
    {L"เวรยามตะวันออก",L"ปราบศัตรูตอนกลางวัน",CT_DAY,0,15,55},
    {L"เสียงหอนหลังรั้ว",L"ปราบศัตรูตอนกลางคืน",CT_NIGHT,0,12,65},
    {L"ผู้คุมทางข้าม",L"กำจัด Elite หรือสูงกว่า",CT_ELITE,0,3,80},
    {L"โค่นหัวหน้ากองโจร",L"โค่นบอสหรือมินิบอส",CT_BOSS,0,1,100},
    {L"ดาบไม่หยุดพัก",L"กำจัดศัตรูขณะคอมโบถึง 10 ขึ้นไป",CT_COMBO,0,6,80},
    {L"เพื่อนร่วมทาง",L"ออกล่าขณะมีสัตว์เลี้ยงพร้อมรบ",CT_BOND,0,20,75},
    {L"เขี้ยวแรก",L"ให้สัตว์เลี้ยงเป็นฝ่ายกำจัดศัตรู",CT_PET,0,5,95},
    {L"ยามราตรีสี่ขา",L"พาสัตว์เลี้ยงออกล่าตอนกลางคืน",CT_BOND|CT_NIGHT,0,15,100},
    {L"แสงเช้าของคู่หู",L"ให้สัตว์เลี้ยงกำจัดศัตรูตอนกลางวัน",CT_DAY|CT_PET,0,8,110},
    {L"คู่ปราบอสูร",L"ปราบ Elite ขึ้นไปพร้อมสัตว์เลี้ยง",CT_BOND|CT_ELITE,0,5,145},
    {L"นักล่าสองเงา",L"ล่าบอสพร้อมสัตว์เลี้ยง",CT_BOND|CT_BOSS,0,3,185},
    {L"ข้ามเส้นเขตบ้าน",L"ล่าศัตรูไกลจากบ้านเกิด",0,1,25,100},
    {L"คบเพลิงชายแดน",L"ล่าศัตรูหลังฟ้ามืด",CT_NIGHT,1,18,130},
    {L"ขบวนคุ้มกัน",L"ล่า Elite ขึ้นไปตอนกลางวัน",CT_ELITE|CT_DAY,1,6,150},
    {L"ทางลับสองเขต",L"ล่าศัตรูในดินแดนชั้นนอก",0,2,40,180},
    {L"ผู้พิทักษ์ปลายทาง",L"ปราบบอสในเขตห่างไกล",CT_BOSS,2,3,240},
    {L"สุดขอบฟ้า",L"ปราบ Elite ขึ้นไปในเขตลึก",CT_ELITE,3,10,290},
    {L"ตราของช่าง",L"ล่าศัตรูขณะมีโบนัสเซ็ตวัสดุ",CT_SET,0,30,130},
    {L"คมเหล็กกล้า",L"ล่าศัตรูด้วยชุดที่มีโบนัสตีบวก +5 ขึ้นไป",CT_TEMPER,0,30,160},
    {L"โลหะต้องมนตร์",L"ปราบ Elite ขึ้นไปเมื่อมีโบนัสวัสดุและตีบวก",CT_SET|CT_TEMPER|CT_ELITE,0,8,230},
    {L"ล่าผู้มีฉายา",L"กำจัดมอนสเตอร์ Champion",CT_CHAMP,0,3,210},
    {L"ตำนานที่ยังหายใจ",L"กำจัดมอนสเตอร์ Mythic",CT_MYTHIC,0,1,300},
    {L"ราชาแห่งคืนมืด",L"ปราบบอสตอนกลางคืนในเขตชั้นนอก",CT_NIGHT|CT_BOSS,1,5,350}
};
enum { CONTRACT_COUNT=sizeof contracts/sizeof contracts[0] };
typedef struct { BYTE done[CONTRACT_COUNT]; } ContractProgress;
// Preserve the 24-byte v4.2 save. Bit 7 means completed but still unpaid.
enum { CT_PENDING=128, CT_GOLD_LIMIT=2000000000 };
static ContractProgress contractBook;
static wchar_t contractCharacter[80],contractKey[96];
static int contractSync(const State *s){
    if(!s->key[0] || !g_activeWorldId[0])return 0;
    wchar_t key[96];nqIniKey(key,80);wcscat(key,L"_contracts1");
    if(!wcscmp(contractCharacter,s->key) && !wcscmp(contractKey,key))return 1;
    ContractProgress data={0};
    if(!GetPrivateProfileStructW(s->key,key,&data,sizeof data,file)){
        wchar_t probe[4];
        if(GetPrivateProfileStringW(s->key,key,L"",probe,4,file))return 0;
        memset(&data,0,sizeof data);
    }
    contractBook=data;wcscpy(contractCharacter,s->key);wcscpy(contractKey,key);
    return 1;
}
static void contractKill(State *s,BYTE *player,int elite,int boss,int pet,unsigned tier){
    if(!player || !contractSync(s))return;
    unsigned flags=(elite?CT_ELITE:0)|(boss?CT_BOSS:0)|(s->isNight?CT_NIGHT:CT_DAY)|
        (pet?CT_PET:0)|(s->hasPetActive?CT_BOND:0)|(s->combo>=10?CT_COMBO:0)|
        (s->setBonus.matGroup?CT_SET:0)|(s->setBonus.temperTier?CT_TEMPER:0)|
        (tier==MOB_CHAMPION?CT_CHAMP:0)|(tier==MOB_MYTHIC?CT_MYTHIC:0);
    ContractProgress next=contractBook;
    unsigned reward=0;
    int *wallet=(int*)(player+0xAAC);
    int before=*wallet;
    for(unsigned i=0;i<CONTRACT_COUNT;i++){
        const HuntContract *c=contracts+i;
        if(next.done[i]<c->count && (flags&c->flags)==c->flags && s->zoneRing>=c->ring){
            if(++next.done[i]==c->count)next.done[i]|=CT_PENDING;
        }
        if(next.done[i]==(CT_PENDING|c->count) && before>=0 &&
           (uint64_t)before+reward+c->gold<=CT_GOLD_LIMIT){
            reward+=c->gold;
            next.done[i]=(BYTE)c->count;
        }
    }
    if(!memcmp(&next,&contractBook,sizeof next))return;
    // Only commit a payout if the wallet still has the expected balance.
    if(reward && InterlockedCompareExchange((volatile LONG*)wallet,before+(int)reward,before)!=before)return;
    if(!WritePrivateProfileStructW(s->key,contractKey,&next,sizeof next,file)){
        DWORD error=GetLastError();
        if(reward)InterlockedExchangeAdd((volatile LONG*)wallet,-(LONG)reward);
        report("contract progress write failed",error);return;
    }
    for(unsigned i=0;i<CONTRACT_COUNT;i++)if(next.done[i]!=contractBook.done[i] && (next.done[i]&CT_PENDING)){
        queueChat(L"[สัญญา] ทองเต็ม • ใช้ทองแล้วล่าอีกครั้งเพื่อรับรางวัลค้าง",1.f,.86f,.4f);
        break;
    }
    if(reward){
        for(unsigned i=0;i<CONTRACT_COUNT;i++)if(next.done[i]!=contractBook.done[i] && next.done[i]==contracts[i].count){
            wchar_t msg[128];swprintf(msg,128,L"[สัญญาสำเร็จ] %ls • +%u ทอง",contracts[i].title,contracts[i].gold);
            queueChat(msg,1.f,.86f,.4f);
        }
        queueSound(SFX_QUEST_COMPLETE);
    }
    contractBook=next;
}
