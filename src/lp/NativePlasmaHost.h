#pragma once
// ============================================================
// v4.2.2.0 Native Plasma Widget Host (gui.plx live node clone for Character P)
// Clones Cube World's real gui.plx window node (blackwidget_node at gui+0x68)
// under interface_elements_node (hpbar_node->parent), scales/positions it to
// match our panelRect on the main game tick thread, and hides it cleanly when
// P closes, NativeUi=0, or leaving the world.
// ============================================================

static volatile LONG g_plasmaThemeSampled;
static unsigned g_plasmaFillRgb = 0x101722u;
static unsigned g_plasmaFillAlpha = 0xDCu;
static unsigned g_plasmaStrokeRgb = 0xDCEBFAu;

static BYTE *g_plasmaLeftWin;
static BYTE *g_plasmaRightWin;
static BYTE *g_plasmaNavWin;
static BYTE *g_plasmaOwnerParent;
static float g_plasmaBaseW = 256.0f, g_plasmaBaseH = 256.0f;
static float g_plasmaBaseMinX = 0.0f, g_plasmaBaseMinY = 0.0f;
static int g_plasmaInitAttempted;

static int plasmaPtrOk(const void *p){
    uintptr_t v=(uintptr_t)p;
    return v>=0x10000ULL && v<=0x00007FFFFFFFFFFFULL;
}

static int plasmaReadDisplayColor(BYTE *node,unsigned attrOff,unsigned *outRgb,unsigned *outAlpha){
    if(!plasmaPtrOk(node))return 0;
    BYTE *disp=*(BYTE**)(node+0x68);
    if(!plasmaPtrOk(disp))return 0;
    int frame=*(int*)(disp+attrOff+0x3C);
    float *data=*(float**)(disp+attrOff+0x70);
    float *end=*(float**)(disp+attrOff+0x78);
    if(!plasmaPtrOk(data) || !plasmaPtrOk(end) || end<=data)return 0;
    ptrdiff_t count=(end-data)/4;
    if(frame<0 || (ptrdiff_t)frame>=count)frame=0;
    if(count<=0)return 0;
    const float *c=data+(frame*4);
    if(!(c[0]>=0.f && c[0]<=2.f && c[1]>=0.f && c[1]<=2.f && c[2]>=0.f && c[2]<=2.f && c[3]>=0.f && c[3]<=2.f))return 0;
    unsigned r=(unsigned)(fminf(1.f,fmaxf(0.f,c[0]))*255.f+0.5f);
    unsigned g=(unsigned)(fminf(1.f,fmaxf(0.f,c[1]))*255.f+0.5f);
    unsigned b=(unsigned)(fminf(1.f,fmaxf(0.f,c[2]))*255.f+0.5f);
    unsigned a=(unsigned)(fminf(1.f,fmaxf(0.f,c[3]))*255.f+0.5f);
    if(outRgb)*outRgb=(r<<16)|(g<<8)|b;
    if(outAlpha)*outAlpha=a;
    return 1;
}

static int plasmaReadShapeBounds(BYTE *node,float *minX,float *minY,float *maxX,float *maxY){
    if(!plasmaPtrOk(node))return 0;
    BYTE *shape=*(BYTE**)(node+0x58);
    if(!plasmaPtrOk(shape))return 0;
    void **vt=*(void***)shape;
    if(!plasmaPtrOk(vt) || !plasmaPtrOk(vt[6]) || !plasmaPtrOk(vt[7]))return 0;
    typedef float* (*GetVecFn)(void*,float*);
    float hi[2]={0,0}, lo[2]={0,0};
    ((GetVecFn)vt[6])(shape,hi);
    ((GetVecFn)vt[7])(shape,lo);
    if(!(hi[0]==hi[0] && hi[1]==hi[1] && lo[0]==lo[0] && lo[1]==lo[1]))return 0;
    float w=hi[0]-lo[0], h=hi[1]-lo[1];
    if(w<4.f || w>4096.f || h<4.f || h>4096.f)return 0;
    *minX=lo[0]; *minY=lo[1]; *maxX=hi[0]; *maxY=hi[1];
    return 1;
}

static int plasmaSetNodeRect(BYTE *node,float localX,float localY,float localW,float localH){
    if(!plasmaPtrOk(node) || localW<=1.f || localH<=1.f)return 0;
    BYTE *tr=*(BYTE**)(node+0x60);
    if(!plasmaPtrOk(tr))return 0;
    // Set scale via Transformation::deformation (0xF8: frame at +0x3C=0x134, data at +0x70=0x168)
    int dFrame=*(int*)(tr+0x134);
    float *dData=*(float**)(tr+0x168);
    float *dEnd=*(float**)(tr+0x170);
    float sx=localW/g_plasmaBaseW, sy=localH/g_plasmaBaseH;
    if(plasmaPtrOk(dData) && plasmaPtrOk(dEnd) && (dEnd-dData)>=16){
        ptrdiff_t dCount=(dEnd-dData)/16;
        if(dFrame<0 || (ptrdiff_t)dFrame>=dCount)dFrame=0;
        float *m=dData+(dFrame*16);
        m[0]=sx; m[1]=0.f; m[2]=0.f; m[3]=0.f;
        m[4]=0.f; m[5]=sy; m[6]=0.f; m[7]=0.f;
        m[8]=0.f; m[9]=0.f; m[10]=1.f; m[11]=0.f;
        m[12]=0.f; m[13]=0.f; m[14]=0.f; m[15]=1.f;
    }else{
        // Fallback: write directly to base_transformation (tr + 0x2A0)
        float *bm=(float*)(tr+0x2A0);
        bm[0]=sx; bm[5]=sy; bm[10]=1.f; bm[15]=1.f;
    }
    // Offset by scaled minX/minY so top-left lands exactly on (localX, localY)
    return guiNodeSetLocalXY(node,localX - g_plasmaBaseMinX*sx,localY - g_plasmaBaseMinY*sy);
}

static void plasmaHideAll(void){
    if(g_plasmaLeftWin)nodeSetVisible(g_plasmaLeftWin,0);
    if(g_plasmaRightWin)nodeSetVisible(g_plasmaRightWin,0);
    if(g_plasmaNavWin)nodeSetVisible(g_plasmaNavWin,0);
    InterlockedExchange(&g_plasmaHostActive,0);
}

static void plasmaInitTemplates(BYTE *game){
    if(g_plasmaInitAttempted || !g_isGameExe || !g_gameBase || !plasmaPtrOk(game))return;
    g_plasmaInitAttempted=1;
    BYTE *gui=game+0x118;
    BYTE *hpNode=*(BYTE**)(gui+0x150);
    BYTE *hpParent=plasmaPtrOk(hpNode)?*(BYTE**)(hpNode+0x40):NULL;
    BYTE *bwNode=*(BYTE**)(gui+0x68);   // blackwidget_node (proven between 0x58 & 0x80)
    BYTE *invW=*(BYTE**)(gui+0x218);    // equipment_inventory_widget (proven)
    BYTE *invNode=plasmaPtrOk(invW)?*(BYTE**)(invW+0x178):NULL;
    if(!plasmaPtrOk(hpParent) || !plasmaPtrOk(bwNode)){
        report("plasma host init skipped",0);
        return;
    }

    // Sample authentic gui.plx fill & stroke colors from blackwidget_node / inventory_node
    unsigned rgb=0, alpha=0, srgb=0;
    if(plasmaReadDisplayColor(bwNode,0x180,&rgb,&alpha)){
        if(alpha>=0x40u){ g_plasmaFillRgb=rgb; g_plasmaFillAlpha=alpha; }
        reportHex("plasma bw fill rgba",((uint64_t)alpha<<24)|rgb);
    }
    if(plasmaReadDisplayColor(bwNode,0x208,&srgb,NULL)){
        g_plasmaStrokeRgb=srgb;
        reportHex("plasma bw stroke rgb",srgb);
    }
    if(plasmaPtrOk(invNode)){
        unsigned irgb=0, ialpha=0;
        if(plasmaReadDisplayColor(invNode,0x180,&irgb,&ialpha))
            reportHex("plasma inv fill rgba",((uint64_t)ialpha<<24)|irgb);
    }
    InterlockedExchange(&g_plasmaThemeSampled,1);

    // Measure native shape bounds of blackwidget_node
    float loX=0,loY=0,hiX=0,hiY=0;
    if(plasmaReadShapeBounds(bwNode,&loX,&loY,&hiX,&hiY)){
        g_plasmaBaseMinX=loX; g_plasmaBaseMinY=loY;
        g_plasmaBaseW=hiX-loX; g_plasmaBaseH=hiY-loY;
        reportI("plasma bw minX",(int)loX); reportI("plasma bw minY",(int)loY);
        reportI("plasma bw width",(int)g_plasmaBaseW); reportI("plasma bw height",(int)g_plasmaBaseH);
    }else{
        report("plasma bw bounds fallback",256);
    }

    // Clone 3 real gui.plx blackwidget_node instances under hpParent (hidden by default)
    typedef BYTE* (*DeepCopyFn)(void*,void*);
    DeepCopyFn deepCopy=(DeepCopyFn)(g_gameBase+0x3308E0);
    g_plasmaLeftWin=deepCopy(bwNode,hpParent);
    g_plasmaRightWin=deepCopy(bwNode,hpParent);
    g_plasmaNavWin=deepCopy(bwNode,hpParent);
    if(plasmaPtrOk(g_plasmaLeftWin))guiNodeSetParent(g_plasmaLeftWin,hpParent);
    if(plasmaPtrOk(g_plasmaRightWin))guiNodeSetParent(g_plasmaRightWin,hpParent);
    if(plasmaPtrOk(g_plasmaNavWin))guiNodeSetParent(g_plasmaNavWin,hpParent);
    g_plasmaOwnerParent=hpParent;
    plasmaHideAll();
    report("plasma host cloned",
           (plasmaPtrOk(g_plasmaLeftWin)?1u:0u)+
           (plasmaPtrOk(g_plasmaRightWin)?1u:0u)+
           (plasmaPtrOk(g_plasmaNavWin)?1u:0u));
}

// Called on main game tick thread.
// NOTE: Live test confirmed gui+0x68 (blackwidget_node) contains baked-in Character Creation
// child offsets and left-side slider ticks, so we keep it disabled until a blank Plasma container
// or clean child-stripped node is verified, preventing transparent/misaligned P backgrounds.
static void syncNativePlasmaHost(BYTE *game,int inWorldNow){
    (void)game; (void)inWorldNow;
    plasmaHideAll();
}
