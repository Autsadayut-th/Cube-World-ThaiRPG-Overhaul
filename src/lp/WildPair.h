// Reuse the same factory as extra mobs, but reserve separate spawn markers.
typedef struct {
    void *(*alloc)(size_t);
    void *(*ctor)(void*);
    LongVec3 *(*position)(void*,LongVec3*,int,int);
    void (*appearance)(int*,void*,void*,char);
    void (*data)(int,int,int,int,int,char*,char*,void*,void*,int*,void*,void*);
    void (*add)(void*,void*);
} WildFactory;
static int wildPair(const WildFactory *api,BYTE *zone,unsigned h,int id,unsigned ring){
    if(id<0 || id>=WILD_COUNT)return 0;
    const WildBreed *b=wildBreeds+id;
    LongVec3 pos[2]={{0}};
    int x=10+(h>>8)%38,y=10+(h>>16)%43;
    api->position(zone,&pos[0],x,y);
    api->position(zone,&pos[1],x+5,y);
    if(pos[0].z<=131072 || pos[1].z<=131072 ||
       fabs((double)pos[0].z-pos[1].z)>3.*65536.)return 0;
    int race=b->race;
    int added=0;
    for(int j=0;j<2;j++){
        BYTE *sp=api->alloc(0x950);
        if(!sp)break;
        api->ctor(sp);
        *(LongVec3*)sp=pos[j];
        *(float*)(sp+0x18)=(float)((h+90u*j)%360u)*.01745329f;
        int kind=wildTameable(id)?PASSIVE:HOSTILE;
        *(int*)(sp+0x1c)=kind;
        *(int*)(sp+0x20)=race;
        *(int*)(sp+0x24)=wildTameable(id)?1:calcSpawnMobLevel(ring,h);
        *(int*)(sp+0x28)=0;
        *(int*)(sp+0x2c)=-1;
        *(int*)(sp+0x30)=WILD_PAIR_MARK;
        *(IntVec2*)(sp+0x8f8)=*(IntVec2*)(zone+0x10);
        api->appearance((int*)(sp+0x20),sp+0x50,NULL,0);
        if(j)wildStyle(sp+0x50,id);
        api->data(kind,race,*(int*)(sp+0x24),*(int*)(sp+0x58),0,
            (char*)sp+0x34,(char*)sp+0x35,sp+0x110,sp+0x8c0,
            (int*)(sp+0x8d8),sp+0x8e0,sp+0x7f0);
        api->add(zone,sp);
        added++;
    }
    return added;
}
