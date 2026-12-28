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

static void miniBlendPx(unsigned *px,int x,int y,unsigned tr,unsigned tg,unsigned tb,unsigned alpha255){
    if(x<0 || x>=MINI_W || y<0 || y>=MINI_H || !alpha255)return;
    unsigned dst=px[y*MINI_W+x];
    if((dst&0x00ffffffu)==0x00010203u)return;
    unsigned dr=(dst>>16)&0xffu,dg=(dst>>8)&0xffu,db=dst&0xffu;
    unsigned inv=255u-alpha255;
    unsigned r=(dr*inv + tr*alpha255)/255u;
    unsigned g=(dg*inv + tg*alpha255)/255u;
    unsigned b=(db*inv + tb*alpha255)/255u;
    px[y*MINI_W+x]=(r<<16)|(g<<8)|b;
}

static void miniDrawViewCone(unsigned *px,int cx,int cy,float yawDeg,int shape,int rad,int mapX,int mapY,int mapS){
    // Match miniArrow forward vector: tip at (0,-12) rotated by yaw -> fx=-sin(rad), fy=-cos(rad)
    float r=yawDeg*0.01745329252f;
    float fx=-sinf(r), fy=-cosf(r);
    const int maxD=52;
    const float cosEdge=0.866f; // 30 deg half-angle cone
    int x0=max(mapX,cx-maxD), x1=min(mapX+mapS-1,cx+maxD);
    int y0=max(mapY,cy-maxD), y1=min(mapY+mapS-1,cy+maxD);
    int clipSq=(rad-2)*(rad-2);
    for(int y=y0;y<=y1;y++){
        int dy=y-cy;
        for(int x=x0;x<=x1;x++){
            int dx=x-cx;
            int d2=dx*dx+dy*dy;
            if(d2<16 || d2>maxD*maxD)continue;
            if(shape && d2>clipSq)continue;
            float dist=sqrtf((float)d2);
            float dot=(dx*fx + dy*fy)/dist;
            if(dot<=cosEdge)continue;
            float angFade=(dot-cosEdge)/(1.0f-cosEdge);
            float radFade=1.0f-(dist/(float)maxD);
            unsigned a=(unsigned)(angFade*radFade*72.0f);
            if(a>0)miniBlendPx(px,x,y,215u,242u,255u,a);
        }
    }
}

static void miniDrawDashedPath(unsigned *px,int cx,int cy,float ox,float oy,int shape,float clipR){
    float len=sqrtf(ox*ox+oy*oy);
    if(len<14.f)return;
    float ux=ox/len, uy=oy/len;
    float maxL=len;
    if(shape){
        if(maxL>clipR)maxL=clipR;
    }else{
        float tx=(fabsf(ux)>0.001f)?(clipR/fabsf(ux)):1e6f;
        float ty=(fabsf(uy)>0.001f)?(clipR/fabsf(uy)):1e6f;
        float boxL=(tx<ty)?tx:ty;
        if(maxL>boxL)maxL=boxL;
    }
    int steps=(int)floorf(maxL);
    for(int d=12;d<steps-4;d++){
        // 5px bright cyan-white dash, 4px gap
        if(((d-12)%9)>=5)continue;
        int x=cx+(int)roundf(ux*(float)d);
        int y=cy+(int)roundf(uy*(float)d);
        miniPutPx(px,x+1,y,0x081018u);
        miniPutPx(px,x-1,y,0x081018u);
        miniPutPx(px,x,y+1,0x081018u);
        miniPutPx(px,x,y-1,0x081018u);
        miniPutPx(px,x,y,((d-12)%9==2)?0xe6fbffu:0x38e8ffu);
    }
}

static void miniDrawGradBar(unsigned *px,int x,int y,int w,int h,unsigned topRgb,unsigned botRgb){
    unsigned tr=(topRgb>>16)&0xffu,tg=(topRgb>>8)&0xffu,tb=topRgb&0xffu;
    unsigned br=(botRgb>>16)&0xffu,bg=(botRgb>>8)&0xffu,bb=botRgb&0xffu;
    int den=(h>1)?(h-1):1;
    for(int j=0;j<h;j++){
        unsigned r=tr + ((int)br-(int)tr)*j/den;
        unsigned g=tg + ((int)bg-(int)tg)*j/den;
        unsigned b=tb + ((int)bb-(int)tb)*j/den;
        miniFillRectPx(px,x,y+j,w,1,(r<<16)|(g<<8)|b);
    }
}

static void miniRenderBitmap(HDC d,unsigned *pixels,const MiniSnapshot *view,int shape,int rotate,int alphaPct){
    enum {
        MAP_X = 10, MAP_Y = 30, MAP_S = MINI_VIEW,
        CX = MAP_X + MAP_S/2, CY = MAP_Y + MAP_S/2,
        RAD = 166
    };
    int nat=(nativeUi!=0);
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
        if(nat){
            // Cube World Vanilla Voxel frame: 2px pure black -> 2px crisp white rim -> 1px black seam
            miniFillRectPx(pixels,MAP_X-5,MAP_Y-5,MAP_S+10,MAP_S+10,0x000000u);
            if(miniMapFrame)miniFillRectPx(pixels,MAP_X-3,MAP_Y-3,MAP_S+6,MAP_S+6,0xf4f6fau);
            miniFillRectPx(pixels,MAP_X-1,MAP_Y-1,MAP_S+2,MAP_S+2,0x000000u);
        }else{
            miniFillRectPx(pixels,MAP_X-4,MAP_Y-4,MAP_S+8,MAP_S+8,0x0b121au);
            if(miniMapFrame)miniFillRectPx(pixels,MAP_X-2,MAP_Y-2,MAP_S+4,MAP_S+4,0x49667au);
        }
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
                if(d2>ringSq){dstRow[sx]=nat?0x000000u:0x0b121au;continue;}
                if(d2>radSq){
                    if(nat)dstRow[sx]=miniMapFrame?0xf4f6fau:0x3a404au;
                    else dstRow[sx]=miniMapFrame?0x7296aeu:0x2b4052u;
                    continue;
                }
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

    // Subtle crosshair grid lines on terrain + luminous heading view cone
    for(int t=-RAD+12;t<=RAD-12;t+=6){
        miniPutPx(pixels,CX+t,CY,0x273f50u);
        miniPutPx(pixels,CX,CY+t,0x273f50u);
    }
    miniDrawViewCone(pixels,CX,CY,rotate?0.0f:view->yaw,shape,RAD,MAP_X,MAP_Y,MAP_S);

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

    float ex=0,ey=0;
    int eventOff=0;
    if(view->eventKind){
        miniTransformPoint(((float)view->eventX-view->playerX)*pxPerBlock,((float)view->playerY-view->eventY)*pxPerBlock,rotate,cs,sn,&ex,&ey);
        if(miniPointInside(ex,ey,shape,clipR))
            miniDrawDiamond(pixels,CX+(int)roundf(ex),CY+(int)roundf(ey),8,0xce7814u,0x081018u,0xffffffu);
        else eventOff=1;
    }
    // 5. Waypoint marker (dashed guidance path + diamond inside map OR glowing rim arrow)
    int wpOff=0;float wpOx=0,wpOy=0;
    int wpDist=0;
    if(view->hasWp){
        int dx=view->wpX-view->playerX,dy=view->wpY-view->playerY;
        wpDist=(int)roundf(sqrtf((float)dx*(float)dx+(float)dy*(float)dy));
        float wx=(float)dx*pxPerBlock,wy=(float)(-dy)*pxPerBlock;
        miniTransformPoint(wx,wy,rotate,cs,sn,&wpOx,&wpOy);
        miniDrawDashedPath(pixels,CX,CY,wpOx,wpOy,shape,clipR);
        if(miniPointInside(wpOx,wpOy,shape,clipR))
            miniDrawDiamond(pixels,CX+(int)roundf(wpOx),CY+(int)roundf(wpOy),6,0x22d3eeu,0x0c1018u,0xfef08au);
        else wpOff=1;
    }

    // 6. Top and Bottom translucent dark info bars (Cube World Vanilla Voxel or Legacy 4.2.1)
    if(nat){
        miniFillRectPx(pixels,5,0,MINI_W-10,27,0x000000u);
        miniFillRectPx(pixels,7,2,MINI_W-14,23,0xf4f6fau);
        miniFillRectPx(pixels,8,3,MINI_W-16,21,0x000000u);
        miniDrawGradBar(pixels,9,4,MINI_W-18,19,0x1a1d23u,0x0e1014u);
        miniFillRectPx(pixels,5,MINI_H-28,MINI_W-10,27,0x000000u);
        miniFillRectPx(pixels,7,MINI_H-26,MINI_W-14,23,0xf4f6fau);
        miniFillRectPx(pixels,8,MINI_H-25,MINI_W-16,21,0x000000u);
        miniDrawGradBar(pixels,9,MINI_H-24,MINI_W-18,19,0x181b21u,0x0e1014u);
    }else{
        miniFillRectPx(pixels,6,2,MINI_W-12,24,0x0c1520u);
        miniFillRectPx(pixels,6,2,MINI_W-12,1,0x3c586eu);
        miniFillRectPx(pixels,6,25,MINI_W-12,1,0x3c586eu);
        miniFillRectPx(pixels,6,MINI_H-28,MINI_W-12,26,0x0c1520u);
        miniFillRectPx(pixels,6,MINI_H-28,MINI_W-12,1,0x3c586eu);
        miniFillRectPx(pixels,6,MINI_H-3,MINI_W-12,1,0x3c586eu);
    }

    // 7. GDI vector overlays: rim arrows, player arrow, compass badges, Thai info text
    GdiFlush();
    if(eventOff)miniDrawRimArrow(d,CX,CY,ex,ey,shape,shape?(float)(RAD-14):(float)(MAP_S/2-16),RGB(206,120,20),INK);
    if(deathOff)miniDrawRimArrow(d,CX,CY,deathOx,deathOy,shape,shape?(float)(RAD-6):(float)(MAP_S/2-8),RGB(255,58,76),INK);
    if(wpOff)miniDrawRimArrow(d,CX,CY,wpOx,wpOy,shape,shape?(float)(RAD-6):(float)(MAP_S/2-8),RGB(56,240,255),INK);
    miniArrow(d,CX,CY,rotate?0.0f:view->yaw);

    // Compass letters N/S/W/E with crisp dark smoked backing pills for readability on bright snow/sand
    SelectObject(d,getFont(FONT_TINY));
    static const wchar_t *dirs[4]={L"N",L"S",L"W",L"E"};
    const float dirX[4]={0.f,0.f,-1.f,1.f},dirY[4]={-1.f,1.f,0.f,0.f};
    float compR=shape?(float)(RAD-15):(float)(MAP_S/2-15);
    for(int i=0;i<4;i++){
        float rx,ry;
        miniTransformPoint(dirX[i]*compR,dirY[i]*compR,rotate,cs,sn,&rx,&ry);
        if(!shape){
            float m=fmaxf(fabsf(rx),fabsf(ry));
            if(m>1.f){rx=rx/m*compR;ry=ry/m*compR;}
        }
        int bx=CX+(int)roundf(rx)-9,by=CY+(int)roundf(ry)-9;
        stepBox(d,bx,by,18,18,2,INK);
        box(d,bx+1,by+1,16,16,i==0?GOLD:(nat?RGB(154,182,212):RGB(74,104,132)));
        box(d,bx+2,by+2,14,14,RGB(12,18,28));
        label(d,bx,by,18,18,dirs[i],i==0?GOLD:WHITE,DT_CENTER);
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
    label(d,14,5,212,18,topLeft,MINT,DT_LEFT|DT_END_ELLIPSIS);
    label(d,228,5,MINI_W-242,18,topRight,GOLD,DT_RIGHT);

    // Bottom bar: Compact Zone Coords + Zoom/Mode (left) & Waypoint / Death / Live POI counter (right)
    wchar_t botLeft[96],botRight[64];
    static const wchar_t *zTag[]={L"ใกล้",L"ปกติ",L"กว้าง"};
    int zi=(step<=1)?0:(step==2?1:2);
    int zx=(view->playerX>=0)?(view->playerX/256):((view->playerX-255)/256);
    int zy=(view->playerY>=0)?(view->playerY/256):((view->playerY-255)/256);
    swprintf(botLeft,96,L"โซน %d,%d • %ls • %ls",zx,zy,zTag[zi],rotate?L"หมุน":L"เหนือ");

    int nBoss=0,nWild=0,nSmith=0,nElite=0;
    for(int i=0;i<view->n;i++){
        int k=view->dots[i].kind;
        if(k==MDOT_BOSS)nBoss++;
        else if(k==MDOT_WILD_TAME)nWild++;
        else if(k==MDOT_SMITH)nSmith++;
        else if(k==MDOT_ELITE || k==MDOT_MYTHIC)nElite++;
    }
    COLORREF rCol=RGB(154,174,196);
    if(view->hasWp){
        int wdir=calcCompassDir((int64_t)(view->wpX-view->playerX),(int64_t)(view->wpY-view->playerY));
        swprintf(botRight,64,L"หมุด %dม. (%ls)",wpDist,compassShort(wdir));
        rCol=RGB(56,240,255);
    }else if(view->hasDeath){
        int dx=view->deathX-view->playerX,dy=view->deathY-view->playerY;
        int dd=(int)roundf(sqrtf((float)dx*(float)dx+(float)dy*(float)dy));
        swprintf(botRight,64,L"จุดตาย %dม.",dd);
        rCol=CORAL;
    }else if(nBoss>0){
        swprintf(botRight,64,L"บอส %d ใกล้ตัว",nBoss);
        rCol=CORAL;
    }else if(nWild>0){
        swprintf(botRight,64,L"สัตว์หายาก %d",nWild);
        rCol=GOLD;
    }else if(nSmith>0){
        wcscpy(botRight,L"ช่างตีเหล็กใกล้ตัว");
        rCol=MINT;
    }else if(nElite>0){
        swprintf(botRight,64,L"Elite %d ใกล้ตัว",nElite);
        rCol=GOLD;
    }else{
        wcscpy(botRight,L"F11 หมุด • ] ซูม");
    }
    label(d,14,MINI_H-24,192,18,botLeft,WHITE,DT_LEFT|DT_END_ELLIPSIS);
    label(d,208,MINI_H-24,MINI_W-222,18,botRight,rCol,DT_RIGHT|DT_END_ELLIPSIS);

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
    static unsigned last;static int lastShape=-1,lastRot=-1,lastAlpha=-1,lastNative=-1;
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
    int sh=miniMapShape,rot=miniMapRotate,al=miniMapAlpha,nat=(nativeUi!=0);
    int dirty=(last!=serial || sh!=lastShape || rot!=lastRot || al!=lastAlpha || nat!=lastNative);
    if(dirty){
        miniRenderBitmap(d,pixels,&view,sh,rot,al);
        lastShape=sh;lastRot=rot;lastAlpha=al;lastNative=nat;
    }
    if(paintOverlay(swap,pixels,MINI_W,MINI_H,6,dirty,0,0,0,NULL))last=serial;
}

// ============================================================
// Top-Center Authentic Plasma Compass Navigation Bar (hud == 9)
// ============================================================
static void cmpPutPx(unsigned *px,int x,int y,unsigned rgb){
    if(x<0 || x>=COMPASS_W || y<0 || y>=COMPASS_H)return;
    px[y*COMPASS_W+x]=rgb & 0x00ffffffu;
}
static void cmpFillRect(unsigned *px,int x,int y,int w,int h,unsigned rgb){
    int x0=x<0?0:x,y0=y<0?0:y,x1=(x+w>COMPASS_W)?COMPASS_W:(x+w),y1=(y+h>COMPASS_H)?COMPASS_H:(y+h);
    unsigned c=rgb & 0x00ffffffu;
    for(int yy=y0;yy<y1;yy++){
        unsigned *row=px+yy*COMPASS_W;
        for(int xx=x0;xx<x1;xx++)row[xx]=c;
    }
}
static void cmpGradBar(unsigned *px,int x,int y,int w,int h,unsigned topRgb,unsigned botRgb){
    unsigned tr=(topRgb>>16)&0xffu,tg=(topRgb>>8)&0xffu,tb=topRgb&0xffu;
    unsigned br=(botRgb>>16)&0xffu,bg=(botRgb>>8)&0xffu,bb=botRgb&0xffu;
    int den=(h>1)?(h-1):1;
    for(int j=0;j<h;j++){
        unsigned r=tr + ((int)br-(int)tr)*j/den;
        unsigned g=tg + ((int)bg-(int)tg)*j/den;
        unsigned b=tb + ((int)bb-(int)tb)*j/den;
        cmpFillRect(px,x,y+j,w,1,(r<<16)|(g<<8)|b);
    }
}
static void cmpDiamond(unsigned *px,int cx,int cy,int rad,unsigned fill,unsigned edge,unsigned core){
    for(int dy=-rad;dy<=rad;dy++){
        int span=rad-(dy<0?-dy:dy);
        for(int dx=-span;dx<=span;dx++){
            int ad=(dx<0?-dx:dx)+(dy<0?-dy:dy);
            unsigned col=(ad==rad)?edge:(core && ad<=1)?core:fill;
            cmpPutPx(px,cx+dx,cy+dy,col);
        }
    }
}
static void cmpDeathX(unsigned *px,int cx,int cy){
    for(int d=-3;d<=3;d++){
        cmpPutPx(px,cx+d,cy+d-1,0x081018u); cmpPutPx(px,cx+d,cy+d+1,0x081018u);
        cmpPutPx(px,cx+d,cy-d-1,0x081018u); cmpPutPx(px,cx+d,cy-d+1,0x081018u);
    }
    for(int d=-3;d<=3;d++){
        cmpPutPx(px,cx+d,cy+d,0xff3b4eu);
        cmpPutPx(px,cx+d,cy-d,0xff3b4eu);
    }
}
static float compassRelAngle(float wx,float wy,float fx,float fy,float rx,float ry){
    float fwd=wx*fx + wy*fy;
    float rgt=wx*rx + wy*ry;
    return atan2f(rgt,fwd);
}

static void compassRenderBitmap(HDC d,unsigned *pixels,const MiniSnapshot *view){
    const unsigned KEY=0x00010203u;
    const int tapeX=10, tapeY=2, tapeW=COMPASS_W-20, tapeH=24;
    const int cx=COMPASS_W/2, halfW=(tapeW/2)-18;
    const float fovRad=1.309f; // +-75 deg visible across compass tape
    int nat=(nativeUi!=0);
    for(int i=0;i<COMPASS_W*COMPASS_H;i++)pixels[i]=KEY;

    // 1. Compass Tape Frame (Cube World Vanilla Black-White Voxel or Legacy 4.2.1)
    if(nat){
        cmpFillRect(pixels,tapeX-3,tapeY-2,tapeW+6,tapeH+4,0x000000u);
        cmpFillRect(pixels,tapeX-1,tapeY,tapeW+2,tapeH,0xf4f6fau);
        cmpFillRect(pixels,tapeX,tapeY+1,tapeW,tapeH-2,0x000000u);
        cmpGradBar(pixels,tapeX+1,tapeY+2,tapeW-2,tapeH-4,0x1a1d23u,0x0e1014u);
    }else{
        cmpFillRect(pixels,tapeX-2,tapeY-2,tapeW+4,tapeH+4,0x0b121au);
        cmpFillRect(pixels,tapeX-1,tapeY-1,tapeW+2,tapeH+2,0x49667au);
        cmpFillRect(pixels,tapeX,tapeY,tapeW,tapeH,0x0c1520u);
    }
    // Subtle center heading reticle caret (top)
    for(int j=0;j<4;j++)cmpFillRect(pixels,cx-(3-j),tapeY+j,1+2*(3-j),1,0xffd166u);

    // Player forward & right unit vectors (+wx=East, +wy=South)
    float yawRad=view->yaw*0.01745329252f;
    float fx=-sinf(yawRad), fy=-cosf(yawRad);
    float rx=-fy, ry=fx;

    // 2. Scrolling degree ticks (every 15 deg)
    for(int deg=0;deg<360;deg+=15){
        float a=(float)deg*0.01745329252f;
        float rel=compassRelAngle(sinf(a),-cosf(a),fx,fy,rx,ry);
        if(fabsf(rel)>fovRad)continue;
        int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
        int major=(deg%45==0);
        cmpFillRect(pixels,sx,tapeY+(major?17:19),1,major?6:4,major?0x9cb8d4u:0x4b637cu);
    }

    // 3. Destination sub-strip background (ONLY drawn when active waypoint is set!)
    int hasWp=view->hasWp;
    int wpDist=0, wpDir=0;
    if(hasWp){
        int dx=view->wpX-view->playerX, dy=view->wpY-view->playerY;
        wpDist=(int)roundf(sqrtf((float)dx*(float)dx+(float)dy*(float)dy));
        wpDir=calcCompassDir((int64_t)dx,(int64_t)dy);
        int pillW=308, pillX=(COMPASS_W-pillW)/2, pillY=27, pillH=19;
        cmpFillRect(pixels,pillX-2,pillY-1,pillW+4,pillH+2,0x000000u);
        cmpFillRect(pixels,pillX,pillY,pillW,pillH,nat?0xf4f6fau:0x3c586eu);
        cmpGradBar(pixels,pillX+1,pillY+1,pillW-2,pillH-2,nat?0x181b21u:0x0c1520u,0x0e1014u);
    }

    // 4. Live POI markers on compass tape (Home, Smith, Wild, Boss, Death, then Waypoint on top!)
    int pBoss=0,pBossX=0,pBossY=0,pWild=0,pWildX=0,pWildY=0,pSmith=0,pSmithX=0,pSmithY=0;
    int dBoss=0x7fffffff,dWild=0x7fffffff,dSmith=0x7fffffff;
    for(int i=0;i<view->n;i++){
        int k=view->dots[i].kind, dx=view->dots[i].x, dy=view->dots[i].y, d2=dx*dx+dy*dy;
        if((k==MDOT_BOSS||k==MDOT_MYTHIC) && d2<dBoss){dBoss=d2;pBoss=1;pBossX=dx;pBossY=dy;}
        else if((k==MDOT_WILD_TAME||k==MDOT_WILD_HOSTILE) && d2<dWild){dWild=d2;pWild=1;pWildX=dx;pWildY=dy;}
        else if(k==MDOT_SMITH && d2<dSmith){dSmith=d2;pSmith=1;pSmithX=dx;pSmithY=dy;}
    }
    int my=tapeY+tapeH/2;
    if(view->hasHome){
        float rel=compassRelAngle((float)(view->homeX-view->playerX),(float)(-(view->homeY-view->playerY)),fx,fy,rx,ry);
        if(fabsf(rel)<=fovRad){
            int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
            cmpFillRect(pixels,sx-3,my-3,7,7,0x081018u);
            cmpFillRect(pixels,sx-2,my-2,5,5,0x34d399u);
        }
    }
    if(pSmith){
        float rel=compassRelAngle((float)pSmithX,(float)pSmithY,fx,fy,rx,ry);
        if(fabsf(rel)<=fovRad){
            int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
            cmpFillRect(pixels,sx-4,my-4,9,9,0x081018u);
            cmpFillRect(pixels,sx-3,my-3,7,7,0xfacc15u);
        }
    }
    if(pWild){
        float rel=compassRelAngle((float)pWildX,(float)pWildY,fx,fy,rx,ry);
        if(fabsf(rel)<=fovRad){
            int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
            cmpDiamond(pixels,sx,my,4,0x38ffdeu,0x081018u,0xffffffu);
        }
    }
    if(pBoss){
        float rel=compassRelAngle((float)pBossX,(float)pBossY,fx,fy,rx,ry);
        if(fabsf(rel)<=fovRad){
            int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
            cmpDiamond(pixels,sx,my,5,0xff3b4eu,0x081018u,0xffd166u);
        }
    }
    if(view->hasDeath){
        float rel=compassRelAngle((float)(view->deathX-view->playerX),(float)(-(view->deathY-view->playerY)),fx,fy,rx,ry);
        if(fabsf(rel)<=fovRad){
            int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
            cmpDeathX(pixels,sx,my);
        }
    }
    if(view->eventKind){
        float rel=compassRelAngle((float)view->eventX-view->playerX,(float)view->playerY-view->eventY,fx,fy,rx,ry);
        int sx=cx+(int)roundf(fminf(1.f,fmaxf(-1.f,rel/fovRad))*halfW);
        cmpDiamond(pixels,sx,my,8,0xce7814u,0x081018u,0xffffffu);
    }
    int wpEdge=0; // -1=left, +1=right when target is behind FOV
    if(hasWp){
        float rel=compassRelAngle((float)(view->wpX-view->playerX),(float)(-(view->wpY-view->playerY)),fx,fy,rx,ry);
        float clamped=rel;
        if(clamped<-fovRad){clamped=-fovRad;wpEdge=-1;}
        else if(clamped>fovRad){clamped=fovRad;wpEdge=1;}
        int sx=cx+(int)roundf((clamped/fovRad)*(float)halfW);
        cmpDiamond(pixels,sx,my,6,0x22d3eeu,0x081018u,0xfef08au);
    }

    // 5. GDI Cardinal labels & Destination banner text
    GdiFlush();
    static const wchar_t *cNames[8]={L"N",L"NE",L"E",L"SE",L"S",L"SW",L"W",L"NW"};
    for(int i=0;i<8;i++){
        float a=(float)(i*45)*0.01745329252f;
        float rel=compassRelAngle(sinf(a),-cosf(a),fx,fy,rx,ry);
        if(fabsf(rel)>fovRad-0.06f)continue;
        int sx=cx+(int)roundf((rel/fovRad)*(float)halfW);
        int major=(i%2==0);
        SelectObject(d,getFont(major?FONT_SMALL:FONT_TINY));
        label(d,sx-14,tapeY+1,28,18,cNames[i],i==0?GOLD:major?WHITE:MUTE,DT_CENTER);
    }
    if(wpEdge){
        SelectObject(d,getFont(FONT_SMALL));
        label(d,wpEdge<0?(tapeX+2):(tapeX+tapeW-20),tapeY+2,18,20,wpEdge<0?L"<":L">",CYAN,DT_CENTER);
    }
    if(hasWp){
        SelectObject(d,getFont(FONT_TINY));
        wchar_t navTxt[96];
        const wchar_t *lbl=view->wpLabel[0]?view->wpLabel:L"หมุดปลายทาง";
        if(wpDist<=12)swprintf(navTxt,96,L"ถึงเป้าหมาย: %ls!",lbl);
        else{
            int eta=(wpDist+4)/8;
            if(eta<1)eta=1;
            swprintf(navTxt,96,L"นำทาง: %ls • %dม. (%ls) • ~%dวิ",lbl,wpDist,compassShort(wpDir),eta);
        }
        int pillW=308, pillX=(COMPASS_W-pillW)/2;
        label(d,pillX+6,28,pillW-12,17,navTxt,wpDist<=12?MINT:CYAN,DT_CENTER|DT_END_ELLIPSIS);
    }
    GdiFlush();

    // 6. Final alpha pass (clean transparency outside tape + pill)
    for(int y=0;y<COMPASS_H;y++){
        unsigned *row=pixels+y*COMPASS_W;
        for(int x=0;x<COMPASS_W;x++){
            unsigned rgb=row[x]&0x00ffffffu;
            if(rgb==KEY){row[x]=0u;continue;}
            row[x]=(0xE4u<<24)|rgb;
        }
    }
}

static void drawCompassBar(void *swap){
    static HDC d;static unsigned *pixels;static MiniSnapshot view;
    static unsigned last;static int lastNative=-1;
    if(!miniVisible || !miniCompassBar || g_bossBarShown || retouch)return;
    if(!d){
        BITMAPINFO bi={0};bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),COMPASS_W,-COMPASS_H,1,32,BI_RGB};
        HDC tmp=CreateCompatibleDC(NULL);if(!tmp)return;
        HBITMAP bmp=CreateDIBSection(tmp,&bi,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
        if(!bmp){DeleteDC(tmp);return;}
        SelectObject(tmp,bmp);SetBkMode(tmp,TRANSPARENT);d=tmp;
    }
    AcquireSRWLockShared(&miniLock);
    unsigned serial=miniSerial;
    if(last!=serial)view=mini;
    ReleaseSRWLockShared(&miniLock);
    int nat=(nativeUi!=0);
    int dirty=(last!=serial || nat!=lastNative);
    if(dirty){
        compassRenderBitmap(d,pixels,&view);
        lastNative=nat;
    }
    if(paintOverlay(swap,pixels,COMPASS_W,COMPASS_H,9,dirty,0,0,0,NULL))last=serial;
}
