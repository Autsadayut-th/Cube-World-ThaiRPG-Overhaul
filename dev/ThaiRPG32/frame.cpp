#include <stdio.h>
#include <stdlib.h>
#include "../../src/ItemTipFrame.h"
extern "C" int checkFrame(){
    FILE* f=fopen("dev/ThaiRPG32/frame.raw","rb");
    if(!f)return 1;
    static unsigned char buf[755*436*4];
    fread(buf,1,sizeof buf,f);fclose(f);
    auto p=detectTip(buf,755*4,755,436,319,133);
    printf("frame %d %d %d %d\n",p.x,p.y,p.w,p.h);
    static unsigned char full[1920*1080*4];
    f=fopen("dev/ThaiRPG32/fhd.raw","rb");if(!f)return 1;
    fread(full,1,sizeof full,f);fclose(f);
    auto q=detectTip(full,1920*4,1920,1080,960,540);
    printf("FHD %d %d %d %d\n",q.x,q.y,q.w,q.h);
    if(q.x<495 || q.x>515 || q.y<280 || q.y>293 || q.w<350 || q.w>380)return 2;
    f=fopen("dev/ThaiRPG32/croissant.raw","rb");if(!f)return 1;
    fread(full,1,sizeof full,f);fclose(f);
    auto z=detectTip(full+160*4,1920*4,1600,1080,960,540);
    printf("croissant %d %d %d %d\n",z.x+160,z.y,z.w,z.h);
    if(z.y<220||z.y>235)return 3;
    // Right-edge card beyond the former center crop, with inventory rails and scrollbar.
    for(int y=0;y<1080;y++){
        unsigned *row=(unsigned*)(full+7680*y);
        for(int x=1919;x>=0;x--)row[x]=x>=1024?row[x-1024]:0;
        if(y==116 || y==476)for(int x=717;x<1205;x++)row[x]=0xffffff;
        if(y>116 && y<476)row[714]=row[1207]=row[1186]=0xffffff;
    }
    auto right=detectTip(full,7680,1920,1080,1078,207);
    printf("right edge %d %d %d %d\n",right.x,right.y,right.w,right.h);
    if(right.x!=1529 || right.w!=365)return 6;
    for(int y=0;y<1080;y++)for(int x=1500;x<1920;x++)((unsigned*)(full+7680*y))[x]=0;
    if(detectTip(full,7680,1920,1080,1078,207).w)return 7;
    // Regression: bright snow/sky/clouds above the tooltip (>150 bright scanlines) must NOT overflow rails[]
    f=fopen("dev/ThaiRPG32/fhd.raw","rb");if(!f)return 1;
    fread(full,1,sizeof full,f);fclose(f);
    for(int y=10;y<220;y++){
        unsigned char *row=full+y*1920*4;
        for(int x=100;x<600;x++){row[x*4+0]=255;row[x*4+1]=245;row[x*4+2]=240;row[x*4+3]=255;}
    }
    auto snow=detectTip(full,1920*4,1920,1080,960,540);
    printf("FHD+snow %d %d %d %d\n",snow.x,snow.y,snow.w,snow.h);
    if(snow.x<495 || snow.x>515 || snow.y<280 || snow.y>293 || snow.w<350 || snow.w>380)return 4;
    // Guard: NULL / invalid pitch / tiny image must never crash and must return empty frame
    auto bad1=detectTip(NULL,0,0,0,0,0);
    auto bad2=detectTip(full,100,1920,1080,0,0);
    if(bad1.w!=0 || bad2.w!=0)return 5;
    return p.w!=0; // already populated, must not overwrite
}



