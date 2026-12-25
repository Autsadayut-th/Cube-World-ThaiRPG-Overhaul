static void miniArrow(HDC d,int cx,int cy,float yaw){
    float rad=yaw*0.01745329252f,cs=cosf(rad),sn=sinf(rad);
    int u[]={0,8,0,-8},v[]={-13,9,5,9};POINT pts[4];
    for(int i=0;i<4;i++){
        pts[i].x=cx+(int)roundf(u[i]*cs+v[i]*sn);
        pts[i].y=cy+(int)roundf(v[i]*cs-u[i]*sn);
    }
    HPEN pen=CreatePen(PS_SOLID,2,INK);
    HGDIOBJ oldPen=SelectObject(d,pen),oldBrush=SelectObject(d,GetStockObject(DC_BRUSH));
    SetDCBrushColor(d,RGB(255,219,65));Polygon(d,pts,4);
    SelectObject(d,oldBrush);SelectObject(d,oldPen);DeleteObject(pen);
}
static void drawMiniFrame(void *swap){
    static HDC d;static unsigned *pixels;static MiniSnapshot view;static unsigned last;
    if(!miniVisible)return;
    if(!d){
        BITMAPINFO bi={0};bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),MINI_W,-MINI_H,1,32,BI_RGB};
        HDC tmp=CreateCompatibleDC(NULL);if(!tmp)return;
        HBITMAP bmp=CreateDIBSection(tmp,&bi,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
        if(!bmp){DeleteDC(tmp);return;}
        SelectObject(tmp,bmp);SetBkMode(tmp,TRANSPARENT);d=tmp;
    }
    AcquireSRWLockShared(&miniLock);
    unsigned serial=miniSerial;
    if(last!=serial)view=mini;
    ReleaseSRWLockShared(&miniLock);
    int dirty=last!=serial;
    if(dirty){
        COLORREF bg=RGB(12,20,28),line=RGB(59,82,92);
        box(d,0,0,MINI_W,MINI_H,INK);
        if(miniMapFrame)box(d,2,2,MINI_W-4,MINI_H-4,WHITE);
        box(d,4,4,MINI_W-8,MINI_H-8,bg);
        enum { X=10,Y=10,CX=MINI_W/2,CY=MINI_H/2 };
        box(d,X-2,Y-2,MINI_W-16,MINI_H-16,line);GdiFlush();
        for(int y=0;y<MINI_ROWS;y++)for(int x=0;x<MINI_COLS;x++){
            unsigned c=view.terrain[y*MINI_COLS+x];
            if(!c)c=0x182c38;
            unsigned *dest=pixels+(Y+y*2)*MINI_W+X+x*2;
            dest[0]=dest[1]=dest[MINI_W]=dest[MINI_W+1]=c;
        }
        for(int i=0;i<view.n;i++){
            MiniDot p=view.dots[i];
            box(d,CX+p.x-3,CY+p.y-3,7,7,INK);
            box(d,CX+p.x-2,CY+p.y-2,5,5,p.kind==1?CORAL:MINT);
        }
        miniArrow(d,CX+view.playerX-view.px,CY-view.playerY+view.py,view.yaw);
        SelectObject(d,getFont(FONT_HUD16));
        label(d,CX-14,Y,28,22,L"N",GOLD,DT_CENTER);
        label(d,CX-14,Y+257,28,22,L"S",WHITE,DT_CENTER);
        label(d,X,CY-11,24,22,L"W",WHITE,DT_CENTER);
        label(d,X+356,CY-11,24,22,L"E",WHITE,DT_CENTER);
        GdiFlush();
        for(int i=0;i<MINI_W*MINI_H;i++)pixels[i]|=0xff000000u;
    }
    if(paintOverlay(swap,pixels,MINI_W,MINI_H,6,dirty,0,0,0,NULL))last=serial;
}
