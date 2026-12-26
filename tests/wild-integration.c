#include "../src/LevelPoints.c"
#include <assert.h>
static _Alignas(16) BYTE spawns[2][0x950],creatures[2][0x2000],zoneTest[0x500],worldTest[0x800],playerTest[0x2000];
static int added,water,steep;
static void *make(size_t bytes){assert(bytes==0x950 && added<2);return spawns[added];}
static void *construct(void *s){memset(s,0,0x950);return s;}
static LongVec3 *loc(void *zone,LongVec3 *out,int x,int y){
    *out=(LongVec3){x*65536LL,y*65536LL,water?0:steep?x*65536LL:50*65536LL};
    return out;
}
static void appearance(int *race,void *p,void *unused,char ch){
    BYTE *a=p;*(short*)(a+0x18)=1000+*race;*(float*)(a+0x28)=1;
}
static void data(int a,int b,int l,int d,int e,char *f,char *g,void *h,void *i,int *j,void *k,void *m){
    assert(l>0 && l<=5);
}
static void add(void *z,void *ptr){
    BYTE *s=ptr,*c=creatures[added];memset(c,0,0x2000);
    memcpy(c+16,s,24);c[0x60]=s[0x1c];memcpy(c+0x64,s+0x20,4);
    memcpy(c+0x78,s+0x50,0xa0);*(float*)(c+0x180)=100;*(uint64_t*)(c+8)=++added;
}
int main(void){
    WildFactory factory={make,construct,loc,appearance,data,add};
    int counts[6]={0},total=0;
    for(int x=-100;x<100;x++)for(int y=-100;y<100;y++){
        int i=wildPick(wgHash2D(x,y,1234));
        if(i>=0){counts[i]++;total++;}
    }
    assert(total>5200 && total<6000);
    CreatureListNode nodes[3]={0};
    for(int j=0;j<3;j++)nodes[j].next=&nodes[(j+1)%3];
    nodes[1].val=creatures[0];nodes[2].val=creatures[1];
    *(CreatureList*)(worldTest+0x40)=(CreatureList){nodes,2};
    for(int i=0;i<6;i++){
        assert(counts[i]>750);
        added=0;
        assert(wildPair(&factory,zoneTest,123,i,3)==2);
        BYTE *a=creatures[0],*b=creatures[1];
        assert(wildId(a)==-1 && wildId(b)==i && a[0x60]==b[0x60]);
        assert(*(short*)(a+0x90)!=*(short*)(b+0x90));
        assert(*(int64_t*)(b+16)-*(int64_t*)(a+16)==5*65536);
        float x=.4f,y=.4f;wildStat(a,&x,wildBreeds[i].stat);wildStat(b,&y,wildBreeds[i].stat);
        assert(x==.4f && y>x);
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        assert(wildNearby[i].seen && !wildNearby[i].tamed);
        assert(!a[0x958] && !strcmp((char*)b+0x958,wildToken[i]));
        assert(*(short*)(b+0x90)==2469+i*2 && *(short*)(b+0x98)==2470+i*2);
        wchar_t token[16],label[96];swprintf(token,16,L"%hs",wildToken[i]);
        assert(wildLabel(token,wcslen(token),label,96)>0 && !wcscmp(label,wildBreeds[i].name));
        strcpy((char*)b+0x958,"Buddy");
        scanNearbyMonsters(worldTest,playerTest,1,NULL);assert(!strcmp((char*)b+0x958,"Buddy"));
        if(i<3){
            b[0x60]=PET;scanNearbyMonsters(worldTest,playerTest,1,NULL);
            assert(wildNearby[i].tamed && wildId(b)==i);
        }
        b[0x60]=NPC;assert(wildId(b)==-1);
        printf("id %d: %d zones, pair + radar + trait OK\n",i,counts[i]);
    }
    water=1;assert(!wildPair(&factory,zoneTest,123,0,1));
    water=0;steep=1;assert(!wildPair(&factory,zoneTest,123,0,1));
    _Alignas(8) BYTE head[64]={0},node[64]={0};
    *(BYTE**)(zoneTest+0x460)=head;*(BYTE**)(head+8)=node;*(BYTE**)(node+0x28)=spawns[1];
    int has=0;assert(countMarkedZoneSpawns(zoneTest,&has)==0 && has);
    printf("PASS %d/40000 zones, wet/steep rejection, separate pair marker\n",total);
}
