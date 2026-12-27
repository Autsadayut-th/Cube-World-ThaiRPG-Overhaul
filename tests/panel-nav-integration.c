#include "../src/LevelPoints.c"
#include <assert.h>

static void snapshot(const char *path,void *bits,BITMAPINFO *info){
    DWORD size=info->bmiHeader.biWidth*(-info->bmiHeader.biHeight)*4;
    BITMAPFILEHEADER fh={0};
    fh.bfType=0x4d42;fh.bfOffBits=sizeof fh+sizeof(BITMAPINFOHEADER);fh.bfSize=fh.bfOffBits+size;
    FILE *out=fopen(path,"wb");assert(out);
    fwrite(&fh,sizeof fh,1,out);fwrite(info,sizeof(BITMAPINFOHEADER),1,out);
    fwrite(bits,size,1,out);fclose(out);
}
int main(int argc,char **argv){
    static int screens[][2]={{800,600},{1024,768},{1366,768},{1920,1080},{2560,1440},{3840,2160}};
    g_stashLoaded=1;
    ui.draft.level=25;ui.draft.gold=4200;ui.draft.nearSmith=1;
    ui.draft.cls=CLS_WARRIOR;ui.draft.p4.petLevel=25;ui.draft.hasPetActive=1;
    ui.draft.npcQuestCount=6;ui.step=1;
    for(int i=0;i<6;i++)wcscpy(ui.draft.npcQuestTitle[i],nqTitleFor(i+1));
    for(int i=0;i<QUEST_COUNT;i++)ui.draft.quests[i].target=10;
    HDC dc=CreateCompatibleDC(NULL);assert(dc);
    // Start like the game's fresh memory DC, with an easily detected background.
    SetBkMode(dc,OPAQUE);
    SetBkColor(dc,RGB(251,3,249));
    HWND wnd=CreateWindowW(L"STATIC",L"UI test",WS_POPUP,0,0,960,540,NULL,NULL,NULL,NULL);
    assert(wnd);
    for(int s=0;s<6;s++){
        int width=screens[s][0],height=screens[s][1];
        for(int i=0;i<NAV_ROWS;i++){
            opened=ui.mode=navItems[i].mode;
            ui.rail=panelRailFor(ui.mode,width);
            int pw,ph;panelDims(ui.mode,&pw,&ph);
            float scale=panelScale(width,height,pw,ph,0);
            assert(scale>0 && pw*scale<=width && ph*scale<=height);
            float left=width>=pw*scale+56?28:(int)((width-pw*scale)/2);
            float top=(int)((height-ph*scale)/2);
            float rect[]={left,top,scale,width,height};
            memcpy(panelRect,rect,sizeof rect);
            int px,py;
            int tx=ui.rail?36:25,ty=ui.rail?90+i*54:75;
            assert(clientToPanel(wnd,(int)((left+tx*scale)*960/width),(int)((top+ty*scale)*540/height),pw,ph,&px,&py));
            assert(panelHit(ui.mode,px,py)==(ui.rail?navItems[i].cmd:CMD_TAB_STATUS));
            assert(!clientToPanel(wnd,0,0,pw,ph,&px,&py));
            if(ui.rail){
                for(int j=0;j<NAV_ROWS;j++)assert(panelHit(ui.mode,30,90+j*54)==navItems[j].cmd);
                assert(!panelHit(ui.mode,ui.rail+28,75));
            }else assert(panelHit(ui.mode,25,75)==CMD_TAB_STATUS);
            if(s>1)continue;
            BITMAPINFO bi={0};bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),pw,-ph,1,32,BI_RGB};
            void *bits=NULL;HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,NULL,0);
            assert(bmp && bits);HGDIOBJ old=SelectObject(dc,bmp);
            ui.hover=i==4?CMD_PET_SPEC_BASE+1:0;
            drawPanelSurface(dc,&ui,ph);GdiFlush();
            if(ui.mode==PANEL_JOURNAL){
                ui.journal.ready=1;ui.journal.used[0]=1;ui.journal.x[0]=415894774;ui.journal.y[0]=409602696;
                wcscpy(ui.journal.names[0],L"หมู่บ้านริมทะเล");
                ui.journal.hunt.kills=46;ui.journal.hunt.exp=1530;ui.journal.seconds=312;
                ui.draft.setBonus.rarPieces[1]=5;ui.draft.setBonus.rarTier=1;
                ui.draft.setBonus.matPieces[1]=3;ui.draft.setBonus.matGroup=1;ui.draft.setBonus.temperRank=7;
                ui.journal.contractsReady=1;
                for(int page=0;page<5;page++){
                    ui.journal.page=page;ui.hover=0;
                    assert(panelHit(PANEL_JOURNAL,ui.rail+395+76*page,40)==J_TAB+page);
                    drawPanelSurface(dc,&ui,ph);GdiFlush();
                    assert(GetBkMode(dc)==OPAQUE);
                    unsigned filled=0;
                    for(int k=0;k<pw*ph;k++)
                        if((((DWORD*)bits)[k]&0xffffff)==0xfb03f9)filled++;
                    if(filled){fprintf(stderr,"Opaque journal text: %u pixels, page %d\n",filled,page);return 1;}
                    if(ui.rail && argc>3){
                        char path[256];snprintf(path,sizeof path,"%s%d.bmp",argv[3],page);snapshot(path,bits,&bi);
                    }
                }
            }
            if(!ui.rail && argc>2 && i==1)snapshot(argv[2],bits,&bi);
            if(ui.rail){
                assert(GetPixel(dc,9,76+i*54)==MINT);
                if(argc>1 && i==4)snapshot(argv[1],bits,&bi);
            }
            SelectObject(dc,old);DeleteObject(bmp);
        }
    }
    DeleteDC(dc);DestroyWindow(wnd);
    assert(!panelRailFor(PANEL_WORLDS,3840));
    assert(panelHit(PANEL_ADVENTURE,NAV_WIDTH+260,120)==CMD_ADV_UP_BASE);
    assert(panelHit(PANEL_QUESTS,NAV_WIDTH+330,222)==CMD_JOB_NEXT);
    scrollPanelList(PANEL_QUESTS,NAV_WIDTH+100,180,-60);assert(!ui.jobPage);
    scrollPanelList(PANEL_QUESTS,NAV_WIDTH+100,180,-60);assert(ui.jobPage);
    ui.bagTotal=25;
    scrollPanelList(PANEL_STASH,NAV_WIDTH+100,180,-120);assert(ui.stashPage && !ui.bagPage);
    scrollPanelList(PANEL_STASH,NAV_WIDTH+420,285,-240);assert(ui.bagPage==2);
    scrollPanelList(PANEL_STASH,NAV_WIDTH+420,285,-360);assert(ui.bagPage==3 && !pendingP3Cmd);
    puts("PASS seven panels, six resolutions, compact tabs, sidebar, pagination and wheel");
}
