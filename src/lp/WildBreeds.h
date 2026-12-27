#pragma once
// IDs below are private to ThaiRPG. Only known native IDs reach the game.
typedef struct {
    int race,stat;
    float bonus;
    const wchar_t *name,*trait;
} WildBreed;
static const WildBreed wildBreeds[]={
    {19,6,.18f,L"คอลลี่ลมเหนือ",L"ความเร็วโจมตี +18% • หมากฝรั่ง"},
    {25,3,.25f,L"เต่าแกนเพลิง",L"เกราะ +25% • ซินนามอนโรล"},
    {30,5,.08f,L"แมวเงาจันทร์",L"คริติคอล +8 จุด • ลูกอม"},
    {28,1,.16f,L"หมาป่ากะโหลก",L"โจมตี +16%"},
    {46,3,.18f,L"ยักษ์ตาอำพัน",L"เกราะ +18%"},
    {111,4,.25f,L"โกเลมเหมันต์",L"ต้านเวท +25%"},
    {19,1,.16f,L"ลูกหมาป่ากะโหลก",L"โจมตี +16% • หมากฝรั่ง"},
    {30,3,.18f,L"แมวตาอำพัน",L"เกราะ +18% • ลูกอม"},
    {25,4,.25f,L"เต่าแกนเหมันต์",L"ต้านเวท +25% • ซินนามอนโรล"}
};
enum { WILD_ORIGINAL=6, WILD_COUNT=9, WILD_PAIR_MARK=0x57504631 };
static int wildEnabled=1;
// Slots 2469..2480 are the vacant spike accessory entries in the Steam model table.
static const char *wildToken[]={"NW.Collie","Ember.Shell","Moon.Shade","Skull.Wolf","Amber.Eye","Frost.Core","Skull.Pup","Amber.Cat","Frost.Shell"};
static int wildLabel(const wchar_t *text,size_t len,wchar_t *out,size_t cap){
    if(!wildEnabled || !text || !out || len>15)return 0;
    for(int i=0;i<WILD_COUNT;i++){
        if(strlen(wildToken[i])!=len)continue;
        size_t j=0;while(j<len && text[j]==(wchar_t)wildToken[i][j])j++;
        if(j!=len || cap<=wcslen(wildBreeds[i].name))continue;
        wcscpy(out,wildBreeds[i].name);
        static LONG shown[WILD_COUNT];
        if(!InterlockedExchange(&shown[i],1))report("wild Thai label drawn id",i);
        return (int)wcslen(out);
    }
    return 0;
}
// Fixed Steam accessory slots. The native loader owns all sprite storage.
typedef struct {short head,body,hand,foot,tail,shoulder;} WildParts;
static const WildParts wildParts[WILD_COUNT]={
    {2469,2470,2481,2482,2483,0},
    {2471,2472,0,2484,0,0},
    {2473,2474,2485,2486,2487,0},
    {2475,2476,2488,2489,2490,0},
    {2477,2478,2491,2492,0,2503},
    {2479,2480,2493,2494,0,2504},
    {2475,2476,2488,2489,2490,0},
    {2495,2496,2497,2498,2499,0},
    {2500,2501,0,2502,0,0}
};
static int wildTameable(int id){return id<3 || id>=WILD_ORIGINAL;}
static void wildModels(BYTE *app,int id){
    if((unsigned)id>=WILD_COUNT)return;
    const WildParts *m=wildParts+id;
    const short parts[]={m->head,0,m->hand,m->foot,m->body,m->tail,m->shoulder};
    for(int i=0;i<7;i++){
        short *slot=(short*)(app+0x18+2*i);
        if(parts[i] && *slot!=parts[i])*slot=parts[i];
    }
}
static int wildPick(unsigned hash){
    // Preserve the original six spawn locations; use previously empty zones for companions.
    if(hash%100u<14u)return (int)((hash/100u)%WILD_ORIGINAL);
    return hash%100u<21u?WILD_ORIGINAL+(int)((hash/100u)%3u):-1;
}
// Appearance starts at Spawn + 0x50 or Creature + 0x78.
// Use the unused hair tint on these non-humanoid models as a breed tag.
// Keep the native rig, hitbox and movement flags.
static int wildStyle(BYTE *app,int id){
    if(id<0 || id>=WILD_COUNT)return 0;
    wildModels(app,id);
    app[2]=0x3d;app[3]=0xd6;app[4]=(BYTE)(0xa0+id);
    return 1;
}
static int wildId(const BYTE *c){
    if(!wildEnabled || !c || c[0x7a]!=0x3d || c[0x7b]!=0xd6)return -1;
    int id=(int)c[0x7c]-0xa0;
    if(id<0 || id>=WILD_COUNT || *(const int*)(c+0x64)!=wildBreeds[id].race)return -1;
    int kind=c[0x60];
    if(kind!=PET && kind!=HOSTILE && !(wildTameable(id) && kind==PASSIVE))return -1;
    return id;
}
static void wildStat(const BYTE *c,float *value,int stat){
    int id=wildId(c);
    if(id<0 || stat!=wildBreeds[id].stat)return;
    if(stat==5){if(*value<1.f)*value=fminf(1.f,*value+wildBreeds[id].bonus);}
    else *value*=1.f+wildBreeds[id].bonus;
}
