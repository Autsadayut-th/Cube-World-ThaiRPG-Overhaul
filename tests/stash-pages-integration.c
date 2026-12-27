#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    static BYTE player[0x1600],bag[BAG_SCAN_LIMIT*0xA4];
    MsvcVec tab={bag,bag+sizeof bag,bag+sizeof bag};
    MsvcVec *tabs=(MsvcVec*)(player+0x9F0);
    tabs->first=(BYTE*)&tab;
    tabs->last=tabs->end=tabs->first+sizeof tab;
    opened=ui.mode=PANEL_STASH;
    ui.stashPage=1;
    refreshBagPage(&ui,player);
    assert(!ui.bagCount && !ui.bagTotal && !ui.bagPage);
    int prev=hitStash(620,240),next=hitStash(731,240),first=hitStash(414,270);
    assert(prev==CMD_BAG_PREV && next==CMD_BAG_NEXT && first==CMD_STASH_DEPOSIT_BASE);
    command(next);assert(!ui.bagPage);
    for(int i=0;i<BAG_SCAN_LIMIT;i++){
        BYTE *stack=bag+i*0xA4;
        *(int*)stack=1;stack[4]=3;
        *(int*)(stack+8)=i;
    }
    for(int page=0;page<32;page++){
        refreshBagPage(&ui,player);
        assert(ui.bagCount==8 && ui.bagTotal==256 && ui.bagPage==page);
        for(int row=0;row<8;row++){
            command(hitStash(414,270+row*27));
            assert(pendingP3Cmd==1000+page*8+row);
            pendingP3Cmd=0;
        }
        command(next);
        if(page<31){command(first);assert(!pendingP3Cmd);}
    }
    assert(ui.bagPage==31 && ui.stashPage==1);
    command(prev);assert(ui.bagPage==30);
    for(int i=8;i<255;i++)memset(bag+i*0xA4,0,0xA4);
    refreshBagPage(&ui,player);
    assert(ui.bagPage==1 && ui.bagCount==1 && ui.bagItems[0].slotIdx==255);
    command(first);assert(pendingP3Cmd==1255);
    wchar_t temp[MAX_PATH],path[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp) && GetTempFileNameW(temp,L"bag",0,path));
    SharedStashFile sf={0};
    assert(stashDepositFromBag(player,pendingP3Cmd-1000,&sf,path)==1);
    assert(*(int*)(sf.slots[0].item+4)==255 && *(int*)bag==1);
    refreshBagPage(&ui,player);
    assert(ui.bagPage==0 && ui.bagCount==8 && ui.stashPage==1);
    VisualKey before=makeVisualKey(&ui);
    bag[4+0x14]=5;
    refreshBagPage(&ui,player);
    VisualKey after=makeVisualKey(&ui);
    assert(memcmp(&before,&after,sizeof before));
    assert(DeleteFileW(path));
    puts("PASS 32 bag pages, 256 mappings, sparse deposit, page clamp and redraw");
}
