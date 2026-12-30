#pragma once
// Steam 1.0.0-1 / CWSDK73. Do not resize or patch SpriteManager's vectors.
// Only Appearance model indices are changed. No inventory, class or AI edits.
enum { VL_FIRST=2505, VL_PARTS=5, VL_ROLES=8, VL_COUNT=VL_PARTS*VL_ROLES };
static const struct { const char *name; unsigned size,hash; } vlFiles[]={
#include "VillageSlots.inc"
};
_Static_assert(sizeof vlFiles/sizeof *vlFiles==VL_COUNT,"village slot count");
static int vlEnabled;
static int vlRole(unsigned ct){
    switch(ct){
        case 132:return 0; // innkeeper
        case NPC_SMITHY:return 1;
        case NPC_CARPENTER:return 2;
        case NPC_TAILOR:return 3;
        case NPC_WEAPON_VENDOR:return 4;
        case NPC_ARMOR_VENDOR:return 5;
        case 128:return 6; // herbalist costume on ItemVendor
        case 157:return 7; // farmer costume on ShopSupplier
        default:return -1;
    }
}
static int vlFilesReady(const wchar_t *root){
    wchar_t path[MAX_PATH];
    BYTE data[13836];
    for(int i=0;i<VL_COUNT;i++){
        if(swprintf(path,MAX_PATH,L"%ls\\sprites\\%hs",root,vlFiles[i].name)<0)return 0;
        FILE *f=_wfopen(path,L"rb");
        if(!f)return 0;
        size_t n=fread(data,1,sizeof data,f);
        int ok=n==vlFiles[i].size && fgetc(f)==EOF && !ferror(f);
        fclose(f);
        unsigned hash=2166136261u;
        for(size_t j=0;j<n;j++)hash=(hash^data[j])*16777619u;
        if(!ok || hash!=vlFiles[i].hash)return 0;
    }
    return 1;
}
static int vlLayout(const BYTE *image,size_t size){
    // Match this build's contiguous .rdata filename run after Wild Breeds.
    if(size<0x459400 || memcmp(image+0x458d80,"spike-chest1.cub",17) ||
       memcmp(image+0x459050,"fiber-hand1.cub",16))return 0;
    size_t pos=0x459060;
    for(int i=0;i<VL_COUNT;i++){
        size_t len=strlen(vlFiles[i].name)+1;
        if(pos+len>size || memcmp(image+pos,vlFiles[i].name,len))return 0;
        pos=(pos+len+7)&~(size_t)7;
    }
    return 1;
}
static int vlStartup(const wchar_t *ini){
    if(retouch || !g_gameBase || !GetPrivateProfileIntW(L"VillageLife",L"Enabled",1,ini))return 0;
    wchar_t root[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,root,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    wchar_t *sep=wcsrchr(root,L'\\');
    if(!sep || sep-root>MAX_PATH-48)return 0;
    *sep=0;
    __try {
        const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)g_gameBase;
        const IMAGE_NT_HEADERS *pe=(const IMAGE_NT_HEADERS*)(g_gameBase+dos->e_lfanew);
        if(!vlLayout(g_gameBase,pe->OptionalHeader.SizeOfImage))return 0;
    } __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    return vlFilesReady(root);
}
static int vlSpritesReady(const BYTE *world){
    // World::spritemanager + 0x10 = std::vector<Sprite*> (MSVC x64).
    if(!world)return 0;
    __try{
        const BYTE *mgr=*(BYTE*const*)(world+0x70);
        if(!mgr)return 0;
        const MsvcVec *v=(const MsvcVec*)(mgr+0x10);
        uintptr_t a=(uintptr_t)v->first,b=(uintptr_t)v->last;
        if(!a||b<a||b>(uintptr_t)v->end||b-a<(VL_FIRST+VL_COUNT)*sizeof(void*)||
           b-a>32768*sizeof(void*)||(b-a)%sizeof(void*))return 0;
        void *const *sprites=(void*const*)v->first;
        for(int i=VL_FIRST;i<VL_FIRST+VL_COUNT;i++){
            if(!sprites[i])return 0;
            for(int j=2469;j<i;j++)if(sprites[i]==sprites[j])return 0;
        }
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static int vlDress(BYTE *c,const BYTE *player){
    if(!c||!player||c==player||(c[0x60]!=NPC&&c[0x60]!=NPC_INTERACT)||
       !(*(float*)(c+0x180)>0.f))return 0;
    int role=vlRole(c[0x14c]);
    if(role<0)return 0;
    uint64_t id=*(const uint64_t*)(c+8);
    if(!id||id==UINT64_MAX||id==*(const uint64_t*)(player+8)||
       id==*(const uint64_t*)(player+OFF_PET_ID)||
       (c[0x7a]==0x3d&&c[0x7b]==0xd6))return 0;
    short *parts=(short*)(c+0x90);
    for(int k=0;k<8;k++)if(parts[k]>=2469&&parts[k]<VL_FIRST)return 0;
    short next[VL_PARTS];
    for(int k=0;k<VL_PARTS;k++)next[k]=(short)(VL_FIRST+role*VL_PARTS+k);
    if(!memcmp(parts,next,sizeof next))return 0;
    memcpy(parts,next,sizeof next);
    static unsigned shown;
    if(!(shown&(1u<<role))){
        shown|=1u<<role;
        report("village life dressed class",c[0x14c]);
    }
    return 1;
}
