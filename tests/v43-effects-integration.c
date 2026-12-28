#include "../src/LevelPoints.c"
#include <assert.h>

static BYTE p[0x1600],host[0x600],zone[0x600],actors[5][0x1600];
static CreatureListNode root,local,nodes[5];
static int made,removed,low,failAt=9;
static void *reserveActor(size_t size){
    assert(size==0x15F8 && made<5);
    if(made==failAt)return NULL;
    return actors[made++];
}
static BYTE *buildActor(BYTE *c,int64_t *id){
    memset(c,0,0x15F8);memcpy(c+8,id,8);return c;
}
static void appearance(int *race,void *ptr,void *unused,char flag){
    BYTE *a=ptr;
    if(*race==19){
        *(short*)(a+0x26)=380;
        *(float*)(a+0x48)=1;
    }
}
static float maxActorHp(BYTE *c){return 50.f**(unsigned*)(c+0x144);}
static void *addActor(BYTE *world,BYTE *c){
    CreatureListNode *n=nodes+made-1;
    n->next=&root;n->prev=root.prev;n->val=c;root.prev->next=n;root.prev=n;
    (*(CreatureList*)(world+0x40)).size++;return n;
}
static void removeActor(void *w,void *actor){
    assert(w==host && actor!=p);
    for(int i=0;i<made;i++)if(nodes[i].val==actor){
        CreatureListNode *n=nodes+i;
        n->prev->next=n->next;n->next->prev=n->prev;n->val=NULL;
        (*(CreatureList*)(host+0x40)).size--;removed++;return;
    }
    assert(0);
}
static LongVec3 *position(void *z,LongVec3 *out,int x,int y){
    assert(z==zone);
    *out=(LongVec3){x*65536LL,y*65536LL,(low?1:30)*65536LL};return out;
}
static void waveTests(void){
    WaveApi api={reserveActor,buildActor,appearance,maxActorHp,addActor,removeActor,position};
    WaveRoster r={0};
    root.next=root.prev=&local;local.next=local.prev=&root;local.val=p;
    *(CreatureList*)(host+0x40)=(CreatureList){&root,1};
    *(uint64_t*)(p+8)=123;
    assert(waveSolo(host,123) && !waveSolo(host,456));
    MiniZoneNode head={0},node={.zone=zone};
    head.next=&node;node.next=&head;
    *(MiniZoneNode**)(host+0x468)=&head;*(size_t*)(host+0x470)=1;*(BYTE**)(zone+8)=host;
    for(int kind=1;kind<=2;kind++)for(int wave=1;wave<=(kind==1?3:2);wave++){
        Trial43 t={kind,32,32,wave,0,9999,2};
        made=removed=0;
        assert(waveSpawn(host,&r,t,30*65536,&api));
        assert(r.n==lwGoal(t) && r.n==made);
        for(int i=0;i<made;i++){
            BYTE *c=actors[i];
            assert(c[0x60]==HOSTILE && *(float*)(c+0x180)>0 && !c[0x14c]);
            assert(waveOwned(&r,*(uint64_t*)(c+8)));
            MobInfo mi=classifyMonster(c,0);
            if(wave==2)assert(mi.tier==MOB_ELITE);
            if(wave==3)assert(mi.isBoss);
        }
        actors[0][0x60]=PLAYER;assert(!waveSolo(host,123));actors[0][0x60]=HOSTILE;
        waveClear(host,&r,&api);assert(made==removed && waveSolo(host,123) && !r.n);
        assert(!waveElite(*(uint64_t*)(actors[0]+8)));
    }
    Trial43 t={LW_PORTAL,32,32,1};
    made=removed=0;low=1;assert(!waveSpawn(host,&r,t,30*65536,&api) && !made);
    low=0;failAt=2;assert(!waveSpawn(host,&r,t,30*65536,&api));
    assert(!r.n && removed==2 && waveSolo(host,123));
}
static void wingTests(void){
    AwakenVisualState av={0};
    awakeningWing=wingFromFactory(appearance);assert(awakeningWing==380);
    *(float*)(p+0x84)=*(float*)(p+0xb4)=*(float*)(p+0x180)=1;
    *(short*)(p+0x9e)=-1;*(float*)(p+0xc0)=.75f;*(float*)(p+0x11c)=2.25f;
    *(float*)(p+0x88)=1.4f;*(float*)(p+0x8c)=1.3f;p[0x128]=42;
    for(int i=0;i<3;i++){
        awakenVisualsEnabled=1;*(float*)(p+0x180)=1;
        awakenVisualsStep(&av,p,100+i*100,1);
        assert(*(short*)(p+0x9e)==380 && *(float*)(p+0xc0)>0);
        if(i==0)awakenVisualsRestore(&av,p);
        else{
            if(i==1)awakenVisualsEnabled=0;else *(float*)(p+0x180)=0;
            awakenVisualsStep(&av,p,125+i*100,0);
        }
        assert(*(float*)(p+0xc0)==.75f && *(short*)(p+0x9e)==-1 && *(float*)(p+0x11c)==2.25f);
        assert(*(float*)(p+0x88)==1.4f && *(float*)(p+0x8c)==1.3f && p[0x128]==42);
    }
}
static NovaNode puddle;
static void *trailAlloc(size_t n){assert(n==sizeof puddle);return &puddle;}
static void impactTests(void){
    BYTE *c=actors[0],*d=actors[1];
    *(uint64_t*)(c+8)=101;*(uint64_t*)(d+8)=102;
    c[0x60]=d[0x60]=HOSTILE;
    *(float*)(p+0x180)=50;
    *(float*)(c+0x180)=*(float*)(d+0x180)=100;
    nodes[0]=(CreatureListNode){nodes+1,&root,c};nodes[1]=(CreatureListNode){&root,nodes,d};
    root.next=nodes;root.prev=nodes+1;*(CreatureList*)(host+0x40)=(CreatureList){&root,2};
    state.maxHP=100;state.spiritTotal=4;
    state.spiritFire=state.spiritIce=state.spiritWind=state.spiritUnholy=1;
    NovaNode sentinel={.next=&sentinel,.prev=&sentinel};
    NovaList trail={&sentinel,0};
    assert(hitFireTrail(&trail,p,c,2.5f,trailAlloc));
    assert(trail.count==1 && sentinel.next==&puddle && sentinel.prev==&puddle);
    assert(puddle.shot.owner==123 && puddle.shot.type==6 && puddle.shot.subtype==5);
    assert(!memcmp(puddle.shot.pos,c+16,24) && puddle.shot.damage==2.5f && puddle.shot.ttl==350);
    sentinel.prev=NULL;assert(!hitFireTrail(&trail,p,c,2.5f,trailAlloc));
    hitObserve(&state,host,p,1000);
    hitArrowCue(c+16,1005);*(float*)(c+0x180)=73;*(unsigned*)(p+0x70)=1;
    hitObserve(&state,host,p,1010);
    assert(floatSerial==2 && wcsstr(floatEvents[1].label,L"คริ ~27") && wcsstr(floatEvents[2].label,L"น้ำแข็ง"));
    assert(*(float*)(c+0x138)>1 && *(float*)(p+0x180)>50 && !*(float*)(d+0x138));
    state.combo=1;*(unsigned*)(p+0x70)=2;*(float*)(c+0x180)=63;
    hitObserve(&state,host,p,1030);
    assert(floatSerial==3 && !wcscmp(floatEvents[3].label,L"~10"));
    state.combo=2;*(unsigned*)(p+0x70)=3;*(float*)(c+0x180)=60;*(float*)(d+0x180)=52;
    hitObserve(&state,host,p,1040);assert(floatSerial==3);
    hitArrowCue(d+16,1100);assert(!hitArrowMatch(d,1251));
    hitReset();assert(!hits43.last && !arrowCue.time);
}
int main(void){
    waveTests();wingTests();impactTests();
    puts("PASS native actor factory mocks, waves/rollback, wing restore, Spirit hit attribution, arrow crit and ambiguous damage");
}
