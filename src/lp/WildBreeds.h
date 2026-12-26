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
    {111,4,.25f,L"โกเลมเหมันต์",L"ต้านเวท +25%"}
};
enum { WILD_COUNT=6, WILD_PAIR_MARK=0x57504631 };
static int wildEnabled=1;
// Slots 2469..2480 are the vacant spike accessory entries in the Steam model table.
static const char *wildToken[]={"NW.Collie","Ember.Shell","Moon.Shade","Skull.Wolf","Amber.Eye","Frost.Core"};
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
static volatile LONG g_wildLimbReady;
static short g_wildHandIdx[WILD_COUNT];
static short g_wildFootIdx[WILD_COUNT];
static short g_wildTailIdx[WILD_COUNT];

static void wildModels(BYTE *app,int id){
    *(short*)(app+0x18)=(short)(2469+2*id);
    *(short*)(app+0x20)=(short)(2470+2*id);
    if(g_wildLimbReady){
        if(g_wildHandIdx[id]>0)*(short*)(app+0x1C)=g_wildHandIdx[id];
        if(g_wildFootIdx[id]>0)*(short*)(app+0x1E)=g_wildFootIdx[id];
        if(g_wildTailIdx[id]>0)*(short*)(app+0x22)=g_wildTailIdx[id];
    }
}
static int wildPick(unsigned hash){
    return (hash%100u<14u)?(int)((hash/100u)%WILD_COUNT):-1;
}
// Appearance starts at Spawn + 0x50 or Creature + 0x78.
// Use the unused hair tint on these non-humanoid models as a breed tag.
// Only change the visual head and chest slots.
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
    if(id<3 ? (kind!=PASSIVE && kind!=PET && kind!=HOSTILE) : kind!=HOSTILE)return -1;
    return id;
}
static void wildStat(const BYTE *c,float *value,int stat){
    int id=wildId(c);
    if(id<0 || stat!=wildBreeds[id].stat)return;
    if(stat==5){if(*value<1.f)*value=fminf(1.f,*value+wildBreeds[id].bonus);}
    else *value*=1.f+wildBreeds[id].bonus;
}
