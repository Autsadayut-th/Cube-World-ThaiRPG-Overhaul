#pragma once
// Minimap renderer: elevation-shaded terrain, 3 zoom levels, circle/square shape,
// North-Up / Rotate-With-Player, custom markers (Wild Breeds, Boss, Mythic, Elite,
// Pet, Blacksmith, Home, Last Death, Waypoint with rim arrow), and Thai info bars.

static void miniPutPx(unsigned *px,int x,int y,unsigned rgb){
    if(x<0 || x>=MINI_W || y<0 || y>=MINI_H)return;
    px[y*MINI_W+x]=rgb & 0x00ffffffu;
}
static void miniFillRectPx(unsigned *px,int x,int y,int w,int h,unsigned rgb){
    int x0=x<0?0:x,y0=y<0?0:y,x1=(x+w>MINI_W)?MINI_W:(x+w),y1=(y+h>MINI_H)?MINI_H:(y+h);
    unsigned c=rgb & 0x00ffffffu;
    for(int yy=y0;yy<y1;yy++){
        unsigned *row=px+yy*MINI_W;
        for(int xx=x0;xx<x1;xx++)row[xx]=c;
    }
}
static void miniDrawDiamond(unsigned *px,int cx,int cy,int rad,unsigned fill,unsigned edge,unsigned core){
    for(int dy=-rad;dy<=rad;dy++){
        int span=rad-(dy<0?-dy:dy);
        for(int dx=-span;dx<=span;dx++){
            int ad=(dx<0?-dx:dx)+(dy<0?-dy:dy);
            unsigned col=(ad==rad)?edge:(core && ad<=1)?core:fill;
            miniPutPx(px,cx+dx,cy+dy,col);
        }
    }
}
static void miniDrawStar(unsigned *px,int cx,int cy,int rad,unsigned fill,unsigned edge,unsigned core){
    // Crisp 4-point star with dark outline for Wild Breeds
    for(int dy=-rad;dy<=rad;dy++){
        for(int dx=-rad;dx<=rad;dx++){
            int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
            int inStar=(ax==0 && ay<=rad)||(ay==0 && ax<=rad)||(ax<=2 && ay<=2 && ax+ay<=3);
            if(!inStar)continue;
            int isTip=(ax==rad || ay==rad || (ax==2 && ay==1) || (ay==2 && ax==1));
            miniPutPx(px,cx+dx,cy+dy,(ax+ay<=1 && core)?core:isTip?edge:fill);
        }
    }
    // 1px dark outline around outer arms
    static const int ox[]={-1,1,0,0},oy[]={0,0,-1,1};
    for(int i=0;i<4;i++){
        miniPutPx(px,cx+ox[i]*(rad+1),cy+oy[i]*(rad+1),0x0c1018u);
    }
}
static void miniDrawCrown(unsigned *px,int cx,int cy){
    // 11x8 pixel-art crown for Bosses (gold + ruby jewels + dark outline)
    static const char *rows[8]={
        " O   O   O ",
        "OGO OGO OGO",
        "OGGGOGOGGGO",
        "OGGGGGGGGGO",
        "OGGRGGGRGGO",
        "OGGGGGGGGGO",
        "OYYYYYYYYYO",
        " OOOOOOOOO "
    };
    for(int r=0;r<8;r++){
        for(int c=0;c<11;c++){
            char ch=rows[r][c];
            if(ch==' ')continue;
            unsigned col=(ch=='O')?0x0c1018u:(ch=='G')?0xffd84au:(ch=='R')?0xff3048u:0xd98a18u;
            miniPutPx(px,cx-5+c,cy-4+r,col);
        }
    }
}
static void miniDrawHouse(unsigned *px,int cx,int cy){
    // 11x10 pixel-art house for Home
    static const char *rows[10]={
        "     O     ",
        "    OGO    ",
        "   OGGGO   ",
        "  OGGGGGO  ",
        " OGGGGGGGO ",
        "OOWWWWWWWOO",
        " OWWDDDWWO ",
        " OWWDDDWWO ",
        " OWWWWWWWO ",
        " OOOOOOOOO "
    };
    for(int r=0;r<10;r++){
        for(int c=0;c<11;c++){
            char ch=rows[r][c];
            if(ch==' ')continue;
            unsigned col=(ch=='O')?0x0c1018u:(ch=='G')?0x4ade80u:(ch=='W')?0xfef08au:0x92400eu;
            miniPutPx(px,cx-5+c,cy-5+r,col);
        }
    }
}
static void miniDrawDeathX(unsigned *px,int cx,int cy){
    for(int d=-4;d<=4;d++){
        for(int t=-1;t<=1;t++){
            miniPutPx(px,cx+d+t,cy+d,0x0c1018u);
            miniPutPx(px,cx+d,cy+d+t,0x0c1018u);
            miniPutPx(px,cx+d+t,cy-d,0x0c1018u);
            miniPutPx(px,cx+d,cy-d+t,0x0c1018u);
        }
    }
    for(int d=-4;d<=4;d++){
        unsigned c=(d>=-1 && d<=1)?0xfff5f5u:0xff2e44u;
        miniPutPx(px,cx+d,cy+d,c);
        miniPutPx(px,cx+d,cy-d,c);
    }
}
static void miniDrawMarker(unsigned *px,int mx,int my,int kind){
    switch(kind){
    case MDOT_HOSTILE:
        miniFillRectPx(px,mx-2,my-2,5,5,0x0c1018u);
        miniFillRectPx(px,mx-1,my-1,3,3,0xf85b5bu);
        break;
    case MDOT_ELITE:
        miniFillRectPx(px,mx-3,my-3,7,7,0x0c1018u);
        miniFillRectPx(px,mx-2,my-2,5,5,0xffa938u);
        miniPutPx(px,mx,my,0xfff3c4u);
        break;
    case MDOT_MYTHIC:
        miniDrawDiamond(px,mx,my,5,0xffb824u,0x0c1018u,0xff3b3bu);
        break;
    case MDOT_BOSS:
        miniDrawCrown(px,mx,my);
        break;
    case MDOT_NPC:
        miniFillRectPx(px,mx-3,my-3,6,6,0x0c1018u);
        miniFillRectPx(px,mx-2,my-2,4,4,0x5eead4u);
        break;
    case MDOT_SMITH:
        miniFillRectPx(px,mx-4,my-4,9,9,0x0c1018u);
        miniFillRectPx(px,mx-3,my-3,7,7,0xfacc15u);
        miniFillRectPx(px,mx-1,my-1,3,3,0xfffbebu);
        break;
    case MDOT_PET:
        miniDrawDiamond(px,mx,my,4,0xff78d0u,0x0c1018u,0x7ce8ffu);
        break;
    case MDOT_WILD_TAME:
        miniDrawStar(px,mx,my,5,0x38ffdeu,0x0ea5e9u,0xffffffu);
        break;
    case MDOT_WILD_HOSTILE:
        miniDrawStar(px,mx,my,5,0xd946efu,0x7e22ceu,0xffd84au);
        break;
    }
}

static void miniTransformPoint(float wx,float wy,int rotate,float cs,float sn,float *ox,float *oy){
    // wx, wy are pixel offsets from center in North-Up space (+wx=East, +wy=South)
    if(!rotate){*ox=wx;*oy=wy;return;}
    *ox=wx*cs-wy*sn;
    *oy=wx*sn+wy*cs;
}
static int miniPointInside(float ox,float oy,int isCircle,float maxR){
    if(isCircle)return (ox*ox+oy*oy)<=maxR*maxR;
    return fabsf(ox)<=maxR && fabsf(oy)<=maxR;
}
static void miniDrawRimArrow(HDC d,int cx,int cy,float ox,float oy,int isCircle,float rimR,COLORREF fill,COLORREF edge){
    float len=sqrtf(ox*ox+oy*oy);
    if(len<1.f)return;
    float ux=ox/len,uy=oy/len;
    float ax,ay;
    if(isCircle){
        ax=(float)cx+ux*rimR;
        ay=(float)cy+uy*rimR;
    }else{
        float m=fmaxf(fabsf(ux),fabsf(uy));
        ax=(float)cx+(ux/m)*rimR;
        ay=(float)cy+(uy/m)*rimR;
    }
    float px=-uy,py=ux;
    POINT pts[3]={
        {(LONG)roundf(ax+ux*7.f),(LONG)roundf(ay+uy*7.f)},
        {(LONG)roundf(ax-ux*5.f+px*5.5f),(LONG)roundf(ay-uy*5.f+py*5.5f)},
        {(LONG)roundf(ax-ux*5.f-px*5.5f),(LONG)roundf(ay-uy*5.f-py*5.5f)}
    };
    HPEN pen=CreatePen(PS_SOLID,2,edge);
    HGDIOBJ oldPen=SelectObject(d,pen),oldBrush=SelectObject(d,GetStockObject(DC_BRUSH));
    SetDCBrushColor(d,fill);
    Polygon(d,pts,3);
    SelectObject(d,oldBrush);SelectObject(d,oldPen);DeleteObject(pen);
}

static void miniArrow(HDC d,int cx,int cy,float yaw){
    float rad=yaw*0.01745329252f,cs=cosf(rad),sn=sinf(rad);
    int u[]={0,7,0,-7},v[]={-12,8,4,8};POINT pts[4];
    for(int i=0;i<4;i++){
        pts[i].x=cx+(int)roundf(u[i]*cs+v[i]*sn);
        pts[i].y=cy+(int)roundf(v[i]*cs-u[i]*sn);
    }
    HPEN pen=CreatePen(PS_SOLID,2,INK);
    HGDIOBJ oldPen=SelectObject(d,pen),oldBrush=SelectObject(d,GetStockObject(DC_BRUSH));
    SetDCBrushColor(d,RGB(255,219,65));Polygon(d,pts,4);
    SelectObject(d,oldBrush);SelectObject(d,oldPen);DeleteObject(pen);
}

static void miniRenderBitmap(HDC d,unsigned *pixels,const MiniSnapshot *view,int shape,int rotate,int alphaPct){
    enum {
        MAP_X = 10, MAP_Y = 30, MAP_S = MINI_VIEW,
        CX = MAP_X + MAP_S/2, CY = MAP_Y + MAP_S/2,
        RAD = 166
    };
    const unsigned KEY = 0x00010203u;
    for(int i=0;i<MINI_W*MINI_H;i++)pixels[i]=KEY;

    int step=(view->step>=1 && view->step<=3)?view->step:2;
    float pxPerBlock=2.0f/(float)step; // 2 screen pixels per terrain cell
    float radYaw=view->yaw*0.01745329252f;
    float cs=cosf(radYaw),sn=sinf(radYaw);
    float subX=(float)(view->playerX-view->px)/(float)step;
    float subY=(float)(view->playerY-view->py)/(float)step;

    // 1. Render terrain directly into pixel buffer (elevation-shaded + rotated if enabled)
    if(!shape){
        // Clean-edge rectangular frame
        miniFillRectPx(pixels,MAP_X-4,MAP_Y-4,MAP_S+8,MAP_S+8,0x0b121au);
        if(miniMapFrame)miniFillRectPx(pixels,MAP_X-2,MAP_Y-2,MAP_S+4,MAP_S+4,0x49667au);
        miniFillRectPx(pixels,MAP_X,MAP_Y,MAP_S,MAP_S,0x142430u);
    }
    int radSq=RAD*RAD,outerSq=(RAD+4)*(RAD+4),ringSq=(RAD+2)*(RAD+2);
    for(int sy=0;sy<MAP_S;sy++){
        float oy=(float)(sy-MAP_S/2);
        unsigned *dstRow=pixels+(MAP_Y+sy)*MINI_W+MAP_X;
        for(int sx=0;sx<MAP_S;sx++){
            float ox=(float)(sx-MAP_S/2);
            if(shape){
                int d2=(int)(ox*ox+oy*oy);
                if(d2>outerSq)continue;
                if(d2>ringSq){dstRow[sx]=0x0b121au;continue;}
                if(d2>radSq){dstRow[sx]=miniMapFrame?0x7296aeu:0x2b4052u;continue;}
            }
            // Inverse-transform screen pixel offset to terrain grid coords
            float nx,ny;
            if(rotate){
                nx=(ox*cs+oy*sn)*0.5f;
                ny=(-ox*sn+oy*cs)*0.5f;
            }else{
                nx=ox*0.5f;
                ny=oy*0.5f;
            }
            int col=(int)floorf((float)MINI_HALF+subX+nx);
            int row=(int)floorf((float)MINI_HALF-subY+ny);
            unsigned c=0x162834u;
            if(col>=0 && col<MINI_GRID && row>=0 && row<MINI_GRID){
                unsigned sample=view->terrain[row*MINI_GRID+col];
                if(sample)c=sample;
            }
            dstRow[sx]=c;
        }
    }

    // Subtle crosshair grid lines on terrain
    for(int t=-RAD+12;t<=RAD-12;t+=6){
        miniPutPx(pixels,CX+t,CY,0x273f50u);
        miniPutPx(pixels,CX,CY+t,0x273f50u);
    }

    // 2. Draw all creature / wild breed / boss / mythic / pet / blacksmith markers
    float clipR=shape?(float)(RAD-7):(float)(MAP_S/2-7);
    for(int i=0;i<view->n;i++){
        MiniDot p=view->dots[i];
        float ox,oy;
        miniTransformPoint((float)p.x*pxPerBlock,(float)p.y*pxPerBlock,rotate,cs,sn,&ox,&oy);
        if(!miniPointInside(ox,oy,shape,clipR))continue;
        miniDrawMarker(pixels,CX+(int)roundf(ox),CY+(int)roundf(oy),p.kind);
    }

    // 3. Home landmark (inside map)
    if(view->hasHome){
        float wx=(float)(view->homeX-view->playerX)*pxPerBlock;
        float wy=(float)(-(view->homeY-view->playerY))*pxPerBlock;
        float ox,oy;miniTransformPoint(wx,wy,rotate,cs,sn,&ox,&oy);
        if(miniPointInside(ox,oy,shape,clipR))
            miniDrawHouse(pixels,CX+(int)roundf(ox),CY+(int)roundf(oy));
    }

    // 4. Last Death landmark (inside map OR rim arrow if outside)
    int deathOff=0;float deathOx=0,deathOy=0;
    if(view->hasDeath){
        float wx=(float)(view->deathX-view->playerX)*pxPerBlock;
        float wy=(float)(-(view->deathY-view->playerY))*pxPerBlock;
        miniTransformPoint(wx,wy,rotate,cs,sn,&deathOx,&deathOy);
        if(miniPointInside(deathOx,deathOy,shape,clipR))
            miniDrawDeathX(pixels,CX+(int)roundf(deathOx),CY+(int)roundf(deathOy));
        else deathOff=1;
    }

    // 5. Waypoint marker (inside map OR glowing rim arrow if outside)
    int wpOff=0;float wpOx=0,wpOy=0;
    int wpDist=0;
    if(view->hasWp){
        int dx=view->wpX-view->playerX,dy=view->wpY-view->playerY;
        wpDist=(int)roundf(sqrtf((float)dx*(float)dx+(float)dy*(float)dy));
        float wx=(float)dx*pxPerBlock,wy=(float)(-dy)*pxPerBlock;
        miniTransformPoint(wx,wy,rotate,cs,sn,&wpOx,&wpOy);
        if(miniPointInside(wpOx,wpOy,shape,clipR))
            miniDrawDiamond(pixels,CX+(int)roundf(wpOx),CY+(int)roundf(wpOy),6,0x22d3eeu,0x0c1018u,0xfef08au);
        else wpOff=1;
    }

    // 6. Top and Bottom translucent dark info bars
    miniFillRectPx(pixels,6,2,MINI_W-12,24,0x0c1520u);
    miniFillRectPx(pixels,6,2,MINI_W-12,1,0x3c586eu);
    miniFillRectPx(pixels,6,25,MINI_W-12,1,0x3c586eu);
    miniFillRectPx(pixels,6,MINI_H-28,MINI_W-12,26,0x0c1520u);
    miniFillRectPx(pixels,6,MINI_H-28,MINI_W-12,1,0x3c586eu);
    miniFillRectPx(pixels,6,MINI_H-3,MINI_W-12,1,0x3c586eu);

    // 7. GDI vector overlays: rim arrows, player arrow, compass letters, Thai info text
    GdiFlush();
    if(deathOff)miniDrawRimArrow(d,CX,CY,deathOx,deathOy,shape,shape?(float)(RAD-6):(float)(MAP_S/2-8),RGB(255,58,76),INK);
    if(wpOff)miniDrawRimArrow(d,CX,CY,wpOx,wpOy,shape,shape?(float)(RAD-6):(float)(MAP_S/2-8),RGB(56,240,255),INK);
    miniArrow(d,CX,CY,rotate?0.0f:view->yaw);

    // Compass letters N/S/W/E (orbit smoothly in Rotate-With-Player mode!)
    SelectObject(d,getFont(FONT_SMALL));
    static const wchar_t *dirs[4]={L"N",L"S",L"W",L"E"};
    const float dirX[4]={0.f,0.f,-1.f,1.f},dirY[4]={-1.f,1.f,0.f,0.f};
    float compR=shape?(float)(RAD-14):(float)(MAP_S/2-15);
    for(int i=0;i<4;i++){
        float rx,ry;
        miniTransformPoint(dirX[i]*compR,dirY[i]*compR,rotate,cs,sn,&rx,&ry);
        if(!shape){
            float m=fmaxf(fabsf(rx),fabsf(ry));
            if(m>1.f){rx=rx/m*compR;ry=ry/m*compR;}
        }
        int lx=CX+(int)roundf(rx)-10,ly=CY+(int)roundf(ry)-9;
        label(d,lx+1,ly+1,20,18,dirs[i],INK,DT_CENTER);
        label(d,lx,ly,20,18,dirs[i],i==0?GOLD:WHITE,DT_CENTER);
    }

    // Top bar: Biome + Zone Ring + Time (HH:MM กลางวัน/กลางคืน)
    SelectObject(d,getFont(FONT_TINY));
    wchar_t topLeft[96],topRight[64];
    const wchar_t *bName=biomeNameTh(view->biome);
    swprintf(topLeft,96,L"%ls  •  โซน R%d",bName,view->zoneRing);
    if(view->minutes>=0){
        int hh=(view->minutes/60)%24,mm=view->minutes%60;
        int isNight=(hh<6 || hh>=18);
        swprintf(topRight,64,L"%02d:%02d %ls",hh,mm,isNight?L"กลางคืน":L"กลางวัน");
    }else wcscpy(topRight,L"--:--");
    label(d,14,5,216,18,topLeft,MINT,DT_LEFT);
    label(d,228,5,MINI_W-242,18,topRight,GOLD,DT_RIGHT);

    // Bottom bar: Coordinates (X, Y) + Zoom + Mode + Waypoint distance
    wchar_t botLeft[96],botRight[64];
    static const wchar_t *zTag[]={L"ใกล้",L"ปกติ",L"กว้าง"};
    int zi=(step<=1)?0:(step==2?1:2);
    swprintf(botLeft,96,L"X:%d Y:%d  •  %ls %ls",
             view->playerX,view->playerY,zTag[zi],rotate?L"หมุน":L"เหนือ");
    if(view->hasWp)swprintf(botRight,64,L"หมุด %dม.",wpDist);
    else if(view->hasDeath){
        int dx=view->deathX-view->playerX,dy=view->deathY-view->playerY;
        int dd=(int)roundf(sqrtf((float)dx*(float)dx+(float)dy*(float)dy));
        swprintf(botRight,64,L"จุดตาย %dม.",dd);
    }else wcscpy(botRight,L"F10ซ่อน ]ซูม F11หมุด");
    label(d,14,MINI_H-24,226,18,botLeft,WHITE,DT_LEFT);
    label(d,236,MINI_H-24,MINI_W-250,18,botRight,view->hasWp?RGB(56,240,255):view->hasDeath?CORAL:RGB(148,163,184),DT_RIGHT);

    GdiFlush();

    // 8. Final per-pixel alpha pass (true transparency outside circle + adjustable opacity!)
    int pct=(alphaPct<40)?40:(alphaPct>100?100:alphaPct);
    unsigned mapA=(unsigned)((pct*255)/100);
    unsigned barA=(unsigned)(((pct+8>100?100:pct+8)*255)/100);
    for(int y=0;y<MINI_H;y++){
        int isBar=(y<28 || y>=MINI_H-28);
        unsigned a=isBar?barA:mapA;
        unsigned *row=pixels+y*MINI_W;
        for(int x=0;x<MINI_W;x++){
            unsigned rgb=row[x] & 0x00ffffffu;
            if(rgb==KEY){row[x]=0u;continue;}
            if(shape && !isBar){
                float ox=(float)(x-CX),oy=(float)(y-CY);
                float dist=sqrtf(ox*ox+oy*oy);
                if(dist>(float)(RAD+4)){row[x]=0u;continue;}
                if(dist>(float)(RAD+3)){
                    float frac=1.0f-(dist-(float)(RAD+3));
                    unsigned aa=(unsigned)(a*frac);
                    row[x]=(aa<<24)|rgb;
                    continue;
                }
            }
            row[x]=(a<<24)|rgb;
        }
    }
}

static void drawMiniFrame(void *swap){
    static HDC d;static unsigned *pixels;static MiniSnapshot view;
    static unsigned last;static int lastShape=-1,lastRot=-1,lastAlpha=-1;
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
    int sh=miniMapShape,rot=miniMapRotate,al=miniMapAlpha;
    int dirty=(last!=serial || sh!=lastShape || rot!=lastRot || al!=lastAlpha);
    if(dirty){
        miniRenderBitmap(d,pixels,&view,sh,rot,al);
        lastShape=sh;lastRot=rot;lastAlpha=al;
    }
    if(paintOverlay(swap,pixels,MINI_W,MINI_H,6,dirty,0,0,0,NULL))last=serial;
}
