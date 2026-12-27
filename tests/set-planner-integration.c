#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    BYTE gear[10*0xA0]={0};
    for(unsigned n=0;n<=9;n++){
        if(n){
            BYTE *item=gear+n*0xA0;
            item[0]=3;item[0x14]=n<=3?4:2;item[0x1C]=n%2?1:6;
        }
        for(unsigned rank=0;rank<=10;rank++){
            SetBonusSummary s=calcSetBonusesFromRaw(gear,10,rank,1,0);
            assert(s.temperRank==rank);
            assert(setNextTemper(rank)==(rank<5?5:rank<8?8:rank<10?10:0));
            assert(s.rarPieces[2]==n && s.rarPieces[4]==min(3u,n));
            assert(s.rarCount==(n<4?0:n<6?4:n<8?6:8));
            assert(setNextRarityCount(n)==(n<4?4:n<6?6:n<8?8:0));
            assert(setMaterialFocus(&s)==(n?1:0));
            assert(s.matPieces[1]==(n+1)/2 && s.matPieces[2]==n/2);
            if(n==5 && rank==7)state.setBonus=s;
        }
    }
    active=inWorld=1;
    MsvcWStr msg={0};msg.res=7;msg.size=5;
    wcscpy(msg.u.buf,L"/SETS");
    SetBonusSummary before=state.setBonus;
    assert(onChat(NULL,&msg));
    assert(chatTail==4 && wcsstr(chatQueue[0].text,L"อีก 1 ชิ้น"));
    assert(wcsstr(chatQueue[1].text,L"3/4") && wcsstr(chatQueue[2].text,L"อีก 1 ชิ้น"));
    assert(wcsstr(chatQueue[3].text,L"+8"));
    assert(!memcmp(&before,&state.setBonus,sizeof before));
    puts("PASS 110 equipment combinations, ties, cracked weapons and /sets summary");
}
