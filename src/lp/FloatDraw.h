#pragma once
// Rasterize Thai once per new slot. The shader animates cached rows at Present rate.
static void drawFloatingText(void *swap){
    if(retouch || inventoryCoversMap)return;
    FloatEvent events[FT_SLOTS];FloatQuad quads[FT_SLOTS+FX_CAP]={0};
    AcquireSRWLockShared(&floatLock);
    FloatCamera cam=floatCamera;
    MotionFrame frame=motionFrame;
    memcpy(events,floatEvents,sizeof events);
    ReleaseSRWLockShared(&floatLock);
    if(!cam.valid)return;
    static unsigned pixels[FT_WIDTH*FT_HEIGHT*FT_SLOTS],rendered[FT_SLOTS];
    int dirty=0,n=0;
    uint64_t now=GetTickCount64();
    if(combatFxDetail && motionFlags && now-frame.stamp<160 && frame.count<=FX_CAP){
        n=(int)frame.count;
        memcpy(quads,frame.q,n*sizeof *quads);
    }
    for(int i=0;floatingText && i<FT_SLOTS;i++){
        FloatEvent *e=events+i;
        if(!floatProject(&cam,e,now,&quads[n]))continue;
        quads[n].row=(float)i;
        quads[n].y-=.061f*e->lane;
        n++;
        if(rendered[i]==e->serial)continue;
        BITMAPINFO bi={0};
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),FT_WIDTH,-FT_HEIGHT,1,32,BI_RGB};
        unsigned *bits=NULL;
        HDC dc=CreateCompatibleDC(NULL);
        if(!dc)return;
        HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        if(!bmp){DeleteDC(dc);return;}
        HGDIOBJ prev=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT);SelectObject(dc,getFont(FONT_TITLE));
        box(dc,0,0,FT_WIDTH,FT_HEIGHT,RGB(0,0,0));
        for(int j=-1;j<=1;j+=2){
            label(dc,2+j,0,FT_WIDTH-4,FT_HEIGHT,e->label,RGB(12,16,24),DT_CENTER);
            label(dc,2,j,FT_WIDTH-4,FT_HEIGHT,e->label,RGB(12,16,24),DT_CENTER);
        }
        label(dc,2,0,FT_WIDTH-4,FT_HEIGHT,e->label,e->color,DT_CENTER);
        GdiFlush();
        for(int k=0;k<FT_WIDTH*FT_HEIGHT;k++){
            unsigned c=bits[k]&0xffffffu;
            pixels[i*FT_WIDTH*FT_HEIGHT+k]=c?(0xff000000u|c):0;
        }
        SelectObject(dc,prev);DeleteObject(bmp);DeleteDC(dc);
        rendered[i]=e->serial;dirty=1;
    }
    if(n && !paintFloatAtlas(swap,pixels,dirty,quads,n))memset(rendered,0,sizeof rendered);
}
