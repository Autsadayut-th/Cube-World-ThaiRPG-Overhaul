#pragma once
struct TipFrame {int x,y,w,h;};
static bool bright(const unsigned char *p){return p[0]>180 && p[1]>180 && p[2]>180;}
static bool darkPx(const unsigned char *p){return p[0]<=55 && p[1]<=55 && p[2]<=55;}
static bool isOutlinedRail(const unsigned char *buf,int pitch,int w,int h,int l,int y,int len){
    if(y<4 || y>=h-4)return false;
    int xs[3]={l+len/4, l+len/2, l+(len*3)/4};
    int hits=0;
    for(int i=0;i<3;i++){
        int cx=xs[i];
        if(cx<0 || cx>=w)continue;
        bool above=false,below=false;
        for(int d=1;d<=4;d++){
            if(!above && darkPx(buf+(y-d)*pitch+4*cx))above=true;
            if(!below && darkPx(buf+(y+d)*pitch+4*cx))below=true;
        }
        if(above && below)hits++;
    }
    return hits>=2;
}
static TipFrame detectTip(const unsigned char *buf,int pitch,int w,int h,int mx,int my){
    (void)mx;(void)my;
    if(!buf || w<160 || h<120 || pitch<w*4)return {};
    // Native item cards have two thin white horizontal rails with dark outlines above/below.
    struct Rail{int x,y,len;} rails[256];int n=0;
    for(int y=4;y<h-4;y++){
        const unsigned char *row=buf+y*pitch;
        for(int x=0;x<w;){
            if(!bright(row+x*4)){x++;continue;}
            int l=x;while(x<w && bright(row+x*4))x++;
            int len=x-l;
            if(len<155 || len>1100)continue;
            if(!isOutlinedRail(buf,pitch,w,h,l,y,len))continue;
            for(int j=n-1;j>=0;j--){
                Rail a=rails[j];int height=y-a.y;
                if(height<len*.50f || height>len*.82f || abs(a.x-l)>6 || abs(a.len-len)>10)continue;

                // The inventory itself also has white rails and a dark left
                // column. Its scrollbar is an uninterrupted bright strip.
                bool scrollbar=false;
                for(int cx=x-len/12;cx<x && !scrollbar;cx++){
                    int hits=0;
                    for(int k=2;k<=8;k++)
                        if(bright(buf+(a.y+k*height/10)*pitch+4*cx))hits++;
                    scrollbar=hits>=6;
                }
                if(scrollbar)continue;
                int sides=0;
                for(int k=1;k<=5;k++){
                    int sy=a.y+k*height/6;
                    if(sy<0 || sy>=h)continue;
                    const unsigned char *r=buf+sy*pitch;
                    for(int s=0;s<2;s++){
                        for(int off=0;off<len/15;off++){
                            int col=s?x+off:l-off;
                            if(col>=0 && col<w && bright(r+4*col)){sides++;break;}
                        }
                    }
                }
                if(sides<9)continue;
                // Avoid inventory panels and stat cards: only use a blank left column.
                int occupied=0;
                int y0=a.y+height/5, y1=y-height/16;
                int x0=l+len/32, x1=l+len/2;
                if(y0<0)y0=0;
                if(y1>h)y1=h;
                if(x0<0)x0=0;
                if(x1>w)x1=w;
                for(int yy=y0;yy<y1;yy+=2){
                    const unsigned char *r=buf+yy*pitch;
                    for(int xx=x0;xx<x1;xx+=2){
                        const unsigned char *v=r+4*xx;
                        if(v[0]>130 || v[1]>130 || v[2]>130)occupied++;
                    }
                }
                if(occupied<len/16)return {l,a.y,len,height};
            }
            bool dup=false;
            for(int j=n-1;j>=0 && y-rails[j].y<=3;j--){
                if(abs(rails[j].x-l)<=4 && abs(rails[j].len-len)<=6){dup=true;break;}
            }
            if(!dup && n<256)rails[n++]={l,y,len};
        }
    }
    return {};
}
