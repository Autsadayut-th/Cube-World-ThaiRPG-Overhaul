#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include "HudLayout.h"
#include "PanelScale.h"
#include "FloatLayout.h"
#include "CombatFxShader.h"

template<class T> static void drop(T*& p){if(p){p->Release();p=nullptr;}}

struct Surface {
 ID3D11Texture2D* tex=nullptr;
 ID3D11ShaderResourceView* view=nullptr;
 int w=0,h=0;
 bool uploaded=false;
 void clear(){drop(view);drop(tex);w=h=0;uploaded=false;}
 bool ensure(ID3D11Device *d,int nw,int nh){
    if(tex&&view&&w==nw&&h==nh)return true;
    clear();
    D3D11_TEXTURE2D_DESC td={};td.Width=nw;td.Height=nh;td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;
    td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    if(FAILED(d->CreateTexture2D(&td,nullptr,&tex))||FAILED(d->CreateShaderResourceView(tex,nullptr,&view))){clear();return false;}
    w=nw;h=nh;uploaded=false;return true;
 }
};

struct SharedGpu {
 ID3D11Device* dev=nullptr;
 ID3D11DeviceContext* ctx=nullptr;
 ID3D11VertexShader* vs=nullptr;
 ID3D11PixelShader* ps=nullptr;
 ID3D11PixelShader* fxPs=nullptr;
 ID3D11PixelShader* impactPs=nullptr;
 ID3D11PixelShader* motionPs=nullptr;
 ID3D11PixelShader* floatPs=nullptr;
 ID3D11Buffer* fxCB=nullptr;
 ID3D11BlendState* blend=nullptr;
 ID3D11RasterizerState* raster=nullptr;
 ID3D11DepthStencilState* depth=nullptr;
 ID3D11Texture2D* cursorTex=nullptr;
 ID3D11ShaderResourceView* cursorView=nullptr;
 bool ready=false;
 void clear(){
    drop(cursorView);drop(cursorTex);drop(depth);drop(raster);drop(ctx);drop(blend);drop(fxCB);drop(fxPs);drop(impactPs);drop(motionPs);drop(floatPs);drop(vs);drop(ps);drop(dev);
    ready=false;
 }
 bool init(ID3D11Device *d){
    clear(); dev=d; dev->AddRef();
    if(FAILED(dev->CreateDeferredContext(0,&ctx)))return false;
    const char src[]=
    "struct V{float4 p:SV_Position;float2 uv:TEXCOORD;};"
    "V vertex(uint i:SV_VertexID){V o;o.uv=float2((i<<1)&2,i&2);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;}"
    "Texture2D t:register(t0);float4 pixel(V v):SV_Target{uint w,h;t.GetDimensions(w,h);return t.Load(int3(v.uv*float2(w,h),0));}";
    ID3DBlob *code=nullptr;
    if(FAILED(D3DCompile(src,sizeof(src)-1,nullptr,nullptr,nullptr,"vertex","vs_4_0",0,0,&code,nullptr)))return false;
    HRESULT ok=dev->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&vs);drop(code);
    if(FAILED(ok)||FAILED(D3DCompile(src,sizeof(src)-1,nullptr,nullptr,nullptr,"pixel","ps_4_0",0,0,&code,nullptr)))return false;
    ok=dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&ps);drop(code);
    if(FAILED(ok))return false;

    const char labelSrc[]=
    "cbuffer Row:register(b0){float4 args;}"
    "Texture2D atlas:register(t0);"
    "float4 labelPixel(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target{"
    "int2 pixel=int2(uv*args.xy);pixel.y+=(int)args.z;"
    "float4 c=atlas.Load(int3(pixel,0));c.a*=args.w;return c;}";
    if(SUCCEEDED(D3DCompile(labelSrc,sizeof(labelSrc)-1,nullptr,nullptr,nullptr,"labelPixel","ps_4_0",0,0,&code,nullptr))){
        dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&floatPs);
        drop(code);
    }
    if(SUCCEEDED(D3DCompile(combatFxSource,sizeof(combatFxSource)-1,nullptr,nullptr,nullptr,"impactPixel","ps_4_0",0,0,&code,nullptr))){
        dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&impactPs);
        drop(code);
    }
    if(SUCCEEDED(D3DCompile(combatFxSource,sizeof(combatFxSource)-1,nullptr,nullptr,nullptr,"fxPixel","ps_4_0",0,0,&code,nullptr))){
        dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&fxPs);
        drop(code);
    }
    if(SUCCEEDED(D3DCompile(combatFxSource,sizeof(combatFxSource)-1,nullptr,nullptr,nullptr,"motionPixel","ps_4_0",0,0,&code,nullptr))){
        dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&motionPs);
        drop(code);
    }
    D3D11_BUFFER_DESC cbd={};
    cbd.ByteWidth=32;
    cbd.Usage=D3D11_USAGE_DYNAMIC;
    cbd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    dev->CreateBuffer(&cbd,nullptr,&fxCB);
    D3D11_BLEND_DESC bd={};auto &b=bd.RenderTarget[0];b.BlendEnable=TRUE;b.SrcBlend=D3D11_BLEND_SRC_ALPHA;b.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
    b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;b.SrcBlendAlpha=D3D11_BLEND_ONE;b.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    if(FAILED(dev->CreateBlendState(&bd,&blend)))return false;

    D3D11_RASTERIZER_DESC rd={};
    rd.FillMode=D3D11_FILL_SOLID;
    rd.CullMode=D3D11_CULL_NONE;
    rd.FrontCounterClockwise=FALSE;
    rd.DepthClipEnable=FALSE;
    rd.ScissorEnable=FALSE;
    rd.MultisampleEnable=FALSE;
    rd.AntialiasedLineEnable=FALSE;
    if(FAILED(dev->CreateRasterizerState(&rd,&raster)))return false;

    D3D11_DEPTH_STENCIL_DESC dd={};
    dd.DepthEnable=FALSE;
    dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc=D3D11_COMPARISON_ALWAYS;
    dd.StencilEnable=FALSE;
    if(FAILED(dev->CreateDepthStencilState(&dd,&depth)))return false;

    // Pre-build 20x28 pixel-art cursor texture once (zero per-frame uploads for cursor movement)
    static const char *ptr[]={
        "1","11","121","1221","12221","122221","1222221","12222221",
        "122222221","1222211111","121221","11 1221","   1221","    11"
    };
    uint32_t curPix[20*28]={};
    for(int i=0;i<14;i++){
        for(int j=0;ptr[i][j]&&j<10;j++){
            if(ptr[i][j]==' ')continue;
            uint32_t col=(ptr[i][j]=='1')?0xFF000000u:0xFFF6FBFFu;
            for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)
                curPix[(i*2+dy)*20+(j*2+dx)]=col;
        }
    }
    D3D11_TEXTURE2D_DESC cd={};cd.Width=20;cd.Height=28;cd.MipLevels=cd.ArraySize=1;cd.SampleDesc.Count=1;
    cd.Format=DXGI_FORMAT_B8G8R8A8_UNORM;cd.Usage=D3D11_USAGE_IMMUTABLE;cd.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA initData={curPix,20*4,0};
    if(FAILED(dev->CreateTexture2D(&cd,&initData,&cursorTex))||FAILED(dev->CreateShaderResourceView(cursorTex,nullptr,&cursorView)))return false;

    ready=true; return true;
 }
};

static SharedGpu gpu;
static Surface movieSurf,panelSurf, hudSurf, bossSurf, mapSurf, dustSurf, titleSurf, compassSurf, textSurf;

static void drawQuad(ID3D11DeviceContext *dc,ID3D11ShaderResourceView *view,float x,float y,float w,float h){
 D3D11_VIEWPORT vp={x,y,w,h,0,1};
 dc->RSSetViewports(1,&vp);
 dc->PSSetShaderResources(0,1,&view);
 dc->Draw(3,0);
}

static bool paintLayer(IDXGISwapChain *swap,const void *pixels,int w,int h,int hud,int dirty,int showCursor,int cx,int cy,float *outRect,const FloatQuad *labels,int count){
 ID3D11Device *d=nullptr;
 if(!swap||FAILED(swap->GetDevice(__uuidof(ID3D11Device),(void**)&d)))return false;
 if(gpu.dev!=d||!gpu.ready){
    movieSurf.clear();panelSurf.clear();hudSurf.clear();bossSurf.clear();mapSurf.clear();dustSurf.clear();titleSurf.clear();compassSurf.clear();textSurf.clear();
    gpu.init(d);
 }
 drop(d);
 if(!gpu.ready)return false;

 if(labels && (!gpu.floatPs || !gpu.fxCB))return false;
 Surface &surf=labels?textSurf:(hud==-2)?movieSurf:(hud==9)?compassSurf:(hud==8)?titleSurf:(hud==7)?dustSurf:(hud==6)?mapSurf:(hud>=3)?bossSurf:((hud>0)?hudSurf:panelSurf);
 if(!surf.ensure(gpu.dev,w,h))return false;

 ID3D11Texture2D *back=nullptr;
 if(FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back))){movieSurf.clear();panelSurf.clear();hudSurf.clear();bossSurf.clear();mapSurf.clear();dustSurf.clear();titleSurf.clear();compassSurf.clear();textSurf.clear();gpu.clear();return false;}
 D3D11_TEXTURE2D_DESC desc;back->GetDesc(&desc);
 if(desc.Width<32||desc.Height<32){drop(back);return true;}
 ID3D11RenderTargetView *target=nullptr;
 HRESULT hr=gpu.dev->CreateRenderTargetView(back,nullptr,&target);drop(back);
 if(FAILED(hr)){movieSurf.clear();panelSurf.clear();hudSurf.clear();bossSurf.clear();mapSurf.clear();dustSurf.clear();titleSurf.clear();compassSurf.clear();textSurf.clear();gpu.clear();return false;}

 float scale=panelScale((float)desc.Width,(float)desc.Height,w,h,hud!=0);
 if(scale<=0.f){drop(target);return false;}
 // Left-dock panels like Cube World Alpha on widescreen so the character stays unobstructed on the right
 // hud == -1: centered modal panel (World Selection over live 3D menu backdrop)
 float x=(hud<0)?(float)(int)((desc.Width-w*scale)/2.f)
                :((desc.Width>=w*scale+56.f)?28.f:(float)(int)((desc.Width-w*scale)/2.f));
 float y=(float)(int)((desc.Height-h*scale)/2.f);
 if(hud==9){
    HudLayout layout=layoutHud((float)desc.Width,(float)desc.Height,(float)w,(float)h,0);
    if(layout.scale<=0.f){drop(target);return false;}
    x=layout.x;y=layout.y;scale=layout.scale;
 }else if(hud==8){
    HudLayout layout=layoutTitleBadge((float)desc.Width,(float)desc.Height,(float)w,(float)h);
    if(layout.scale<=0.f){drop(target);return false;}
    x=layout.x;y=layout.y;scale=layout.scale;
 }else if(hud==7){
    scale=fminf(desc.Height/780.f,desc.Width/1100.f);
    x=floorf((desc.Width-w*scale)*.5f);
    y=floorf(desc.Height*.785f-h*scale*.5f);
 }else if(hud==6){
    float ui=fminf(desc.Height/1080.f,desc.Width/1280.f);
    scale=ui;
    x=floorf(desc.Width-(w+18.f)*scale);
    y=floorf(16.f*scale);
 }else if(hud>0){
    HudLayout layout=layoutHud((float)desc.Width,(float)desc.Height,(float)w,(float)h,hud==2);
    if(layout.scale<=0.f){drop(target);return false;}
    x=layout.x;y=layout.y;scale=layout.scale;
 }
 if(outRect){
    outRect[0]=x;outRect[1]=y;outRect[2]=scale;
    outRect[3]=(float)desc.Width;outRect[4]=(float)desc.Height;
 }

 ID3D11DeviceContext *main=nullptr;
 gpu.dev->GetImmediateContext(&main);
 if(!main){drop(target);return false;}

 // Upload to GPU ONLY when the CPU bitmap actually changed (0 bytes/frame when static)
 if((dirty||!surf.uploaded)&&pixels){
    main->UpdateSubresource(surf.tex,0,nullptr,pixels,w*4,0);
    surf.uploaded=true;
 }

 // Draw on the immediate context so the HUD is not dropped by deferred-context /
 // leftover rasterizer, scissor, or depth state from the game.
 ID3D11RenderTargetView *prevRTV=nullptr;
 ID3D11DepthStencilView *prevDSV=nullptr;
 UINT nvp=1; D3D11_VIEWPORT prevVP={};
 ID3D11BlendState *prevBlend=nullptr; FLOAT prevFactor[4]={}; UINT prevMask=0xffffffff;
 ID3D11RasterizerState *prevRS=nullptr;
 ID3D11DepthStencilState *prevDS=nullptr; UINT prevStencil=0;
 ID3D11VertexShader *prevVS=nullptr; ID3D11PixelShader *prevPS=nullptr;
 ID3D11GeometryShader *prevGS=nullptr;
 ID3D11ShaderResourceView *prevSRV=nullptr;
 ID3D11InputLayout *prevIL=nullptr;
 D3D11_PRIMITIVE_TOPOLOGY prevTopo=D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
 UINT nsc=0; D3D11_RECT prevScissor[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]={};

 main->OMGetRenderTargets(1,&prevRTV,&prevDSV);
 main->RSGetViewports(&nvp,&prevVP);
 main->RSGetScissorRects(&nsc,nullptr);
 if(nsc>D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)nsc=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
 if(nsc)main->RSGetScissorRects(&nsc,prevScissor);
 main->OMGetBlendState(&prevBlend,prevFactor,&prevMask);
 main->RSGetState(&prevRS);
 main->OMGetDepthStencilState(&prevDS,&prevStencil);
 main->VSGetShader(&prevVS,nullptr,nullptr);
 main->PSGetShader(&prevPS,nullptr,nullptr);
 main->GSGetShader(&prevGS,nullptr,nullptr);
 main->PSGetShaderResources(0,1,&prevSRV);
 main->IAGetInputLayout(&prevIL);
 main->IAGetPrimitiveTopology(&prevTopo);

 ID3D11ShaderResourceView *nullSRV=nullptr;
 main->OMSetRenderTargets(1,&target,nullptr);
 main->OMSetBlendState(gpu.blend,nullptr,0xffffffff);
 main->OMSetDepthStencilState(gpu.depth,0);
 main->RSSetState(gpu.raster);
 main->RSSetScissorRects(0,nullptr);
 main->IASetInputLayout(nullptr);
 main->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 main->VSSetShader(gpu.vs,nullptr,0);
 main->PSSetShader(gpu.ps,nullptr,0);
 main->GSSetShader(nullptr,nullptr,0);
 if(labels){
    ID3D11Buffer *previous=nullptr;
    main->PSGetConstantBuffers(0,1,&previous);

    main->PSSetConstantBuffers(0,1,&gpu.fxCB);
    float zoom=fmaxf(.85f,fminf(2.f,desc.Height/900.f));
    // Paint small effects first so even a combined proc cannot cover the text.
    if(gpu.motionPs){
        main->PSSetShader(gpu.motionPs,nullptr,0);
        for(int i=0;i<count;i++){
            const FloatQuad &q=labels[i];
            if(q.row>=0)continue;
            float side=q.side*desc.Height*.5f;
            float x0=(desc.Width+desc.Height*q.x-side)*.5f;
            float y0=(desc.Height*(1+q.y)-side)*.5f;
            if(side<2||x0+side<0||y0+side<0||x0>=desc.Width||y0>=desc.Height)continue;
            D3D11_MAPPED_SUBRESOURCE data={};
            if(FAILED(main->Map(gpu.fxCB,0,D3D11_MAP_WRITE_DISCARD,0,&data)))continue;
            float args[8]={((q.tint>>16)&255)/255.f,((q.tint>>8)&255)/255.f,(q.tint&255)/255.f,
                q.fxStrength,(float)q.fxMask,q.fxAge,q.axisX,q.axisY};
            memcpy(data.pData,args,sizeof args);
            main->Unmap(gpu.fxCB,0);
            drawQuad(main,surf.view,x0,y0,side,side);
        }
    }
    if(gpu.impactPs){
        main->PSSetShader(gpu.impactPs,nullptr,0);
        for(int i=0;i<count;i++){
            const FloatQuad &q=labels[i];
            if(q.row<0||!q.fxMask)continue;
            float side=(q.fxMask==16?142.f:116.f)*zoom;
            float x0=(desc.Width+desc.Height*q.x-side)*.5f;
            float y0=(desc.Height*(1.f+q.impactY)-side)*.5f;
            if(x0+side<0||y0+side<0||x0>=desc.Width||y0>=desc.Height)continue;
            D3D11_MAPPED_SUBRESOURCE data={};
            if(FAILED(main->Map(gpu.fxCB,0,D3D11_MAP_WRITE_DISCARD,0,&data)))continue;
            float args[8]={(float)q.fxMask,q.fxAge,q.fxStrength};
            memcpy(data.pData,args,sizeof args);
            main->Unmap(gpu.fxCB,0);
            drawQuad(main,surf.view,x0,y0,side,side);
        }
    }
    main->PSSetShader(gpu.floatPs,nullptr,0);
    float tw=FT_WIDTH*zoom,th=FT_HEIGHT*zoom;
    for(int i=0;i<count;i++){
        const FloatQuad &q=labels[i];
        if(q.row<0)continue;
        float left=floorf((desc.Width+desc.Height*q.x-tw)*.5f);
        float top=floorf((desc.Height*(1.f+q.y)-th)*.5f);
        if(left+tw<0 || top+th<0 || left>=desc.Width || top>=desc.Height)continue;
        D3D11_MAPPED_SUBRESOURCE data={};
        if(FAILED(main->Map(gpu.fxCB,0,D3D11_MAP_WRITE_DISCARD,0,&data)))continue;
        float args[4]={FT_WIDTH,FT_HEIGHT,q.row*FT_HEIGHT,q.alpha};
        memcpy(data.pData,args,sizeof args);
        main->Unmap(gpu.fxCB,0);
        drawQuad(main,surf.view,left,top,tw,th);
    }
    main->PSSetConstantBuffers(0,1,&previous);drop(previous);
 }else drawQuad(main,surf.view,x,y,w*scale,h*scale);

 if(hud<=0 && showCursor && gpu.cursorView){
    drawQuad(main,gpu.cursorView,x+cx*scale,y+cy*scale,20.f*scale,28.f*scale);
 }

 main->PSSetShaderResources(0,1,&nullSRV);
 main->OMSetRenderTargets(1,&prevRTV,prevDSV);
 if(nvp)main->RSSetViewports(nvp,&prevVP);
 if(nsc)main->RSSetScissorRects(nsc,prevScissor);
 main->OMSetBlendState(prevBlend,prevFactor,prevMask);
 main->RSSetState(prevRS);
 main->OMSetDepthStencilState(prevDS,prevStencil);
 main->VSSetShader(prevVS,nullptr,0);
 main->PSSetShader(prevPS,nullptr,0);
 main->GSSetShader(prevGS,nullptr,0);
 main->PSSetShaderResources(0,1,&prevSRV);
 main->IASetInputLayout(prevIL);
 main->IASetPrimitiveTopology(prevTopo);

 drop(prevRTV);drop(prevDSV);drop(prevBlend);drop(prevRS);drop(prevDS);
 drop(prevVS);drop(prevPS);drop(prevGS);drop(prevSRV);drop(prevIL);
 drop(target);drop(main);
 return true;
}

extern "C" bool paintOverlay(IDXGISwapChain *swap,const void *pixels,int w,int h,int hud,int dirty,int showCursor,int cx,int cy,float *outRect){
 return paintLayer(swap,pixels,w,h,hud,dirty,showCursor,cx,cy,outRect,nullptr,0);
}
extern "C" int paintFloatAtlas(void *swap,const unsigned *pixels,int dirty,const FloatQuad *quads,int count){
 if(!quads || count<1 || count>FT_SLOTS+FX_CAP)return 0;
 return paintLayer((IDXGISwapChain*)swap,pixels,FT_WIDTH,FT_HEIGHT*FT_SLOTS,10,dirty,0,0,0,nullptr,quads,count);
}
extern "C" bool paintSkillFx(IDXGISwapChain *swap,float r,float g,float b,float flashAlpha,float edgeAlpha,float burstProgress,float pulsePhase){
 if(!swap || (flashAlpha<=0.001f && edgeAlpha<=0.001f))return false;
 ID3D11Device *d=nullptr;
 if(FAILED(swap->GetDevice(__uuidof(ID3D11Device),(void**)&d)))return false;
 if(gpu.dev!=d||!gpu.ready){
    movieSurf.clear();panelSurf.clear();hudSurf.clear();bossSurf.clear();mapSurf.clear();dustSurf.clear();titleSurf.clear();compassSurf.clear();textSurf.clear();
    gpu.init(d);
 }
 drop(d);
 if(!gpu.ready||!gpu.fxPs||!gpu.fxCB)return false;

 ID3D11Texture2D *back=nullptr;
 if(FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back)))return false;
 D3D11_TEXTURE2D_DESC desc;back->GetDesc(&desc);
 if(desc.Width<32||desc.Height<32){drop(back);return false;}
 ID3D11RenderTargetView *target=nullptr;
 HRESULT hr=gpu.dev->CreateRenderTargetView(back,nullptr,&target);drop(back);
 if(FAILED(hr))return false;

 ID3D11DeviceContext *main=nullptr;
 gpu.dev->GetImmediateContext(&main);
 if(!main){drop(target);return false;}

 D3D11_MAPPED_SUBRESOURCE mapped={};
 if(SUCCEEDED(main->Map(gpu.fxCB,0,D3D11_MAP_WRITE_DISCARD,0,&mapped))){
    float *vals=(float*)mapped.pData;
    vals[0]=r; vals[1]=g; vals[2]=b; vals[3]=(float)desc.Width/desc.Height;
    vals[4]=flashAlpha; vals[5]=edgeAlpha; vals[6]=burstProgress; vals[7]=pulsePhase;
    main->Unmap(gpu.fxCB,0);
 }else{drop(main);drop(target);return false;}

 ID3D11RenderTargetView *prevRTV=nullptr;
 ID3D11DepthStencilView *prevDSV=nullptr;
 UINT nvp=1; D3D11_VIEWPORT prevVP={};
 ID3D11BlendState *prevBlend=nullptr; FLOAT prevFactor[4]={}; UINT prevMask=0xffffffff;
 ID3D11RasterizerState *prevRS=nullptr;
 ID3D11DepthStencilState *prevDS=nullptr; UINT prevStencil=0;
 ID3D11VertexShader *prevVS=nullptr; ID3D11PixelShader *prevPS=nullptr;
 ID3D11GeometryShader *prevGS=nullptr;
 ID3D11Buffer *prevCB=nullptr;
 ID3D11InputLayout *prevIL=nullptr;
 D3D11_PRIMITIVE_TOPOLOGY prevTopo=D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
 UINT nsc=0; D3D11_RECT prevScissor[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]={};

 main->OMGetRenderTargets(1,&prevRTV,&prevDSV);
 main->RSGetViewports(&nvp,&prevVP);
 main->RSGetScissorRects(&nsc,nullptr);
 if(nsc>D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)nsc=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
 if(nsc)main->RSGetScissorRects(&nsc,prevScissor);
 main->OMGetBlendState(&prevBlend,prevFactor,&prevMask);
 main->RSGetState(&prevRS);
 main->OMGetDepthStencilState(&prevDS,&prevStencil);
 main->VSGetShader(&prevVS,nullptr,nullptr);
 main->PSGetShader(&prevPS,nullptr,nullptr);
 main->GSGetShader(&prevGS,nullptr,nullptr);
 main->PSGetConstantBuffers(0,1,&prevCB);
 main->IAGetInputLayout(&prevIL);
 main->IAGetPrimitiveTopology(&prevTopo);

 D3D11_VIEWPORT vp={0.f,0.f,(float)desc.Width,(float)desc.Height,0.f,1.f};
 main->OMSetRenderTargets(1,&target,nullptr);
 main->OMSetBlendState(gpu.blend,nullptr,0xffffffff);
 main->OMSetDepthStencilState(gpu.depth,0);
 main->RSSetState(gpu.raster);
 main->RSSetScissorRects(0,nullptr);
 main->RSSetViewports(1,&vp);
 main->IASetInputLayout(nullptr);
 main->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 main->VSSetShader(gpu.vs,nullptr,0);
 main->PSSetShader(gpu.fxPs,nullptr,0);
 main->GSSetShader(nullptr,nullptr,0);
 main->PSSetConstantBuffers(0,1,&gpu.fxCB);
 main->Draw(3,0);

 main->OMSetRenderTargets(1,&prevRTV,prevDSV);
 if(nvp)main->RSSetViewports(nvp,&prevVP);
 if(nsc)main->RSSetScissorRects(nsc,prevScissor);
 main->OMSetBlendState(prevBlend,prevFactor,prevMask);
 main->RSSetState(prevRS);
 main->OMSetDepthStencilState(prevDS,prevStencil);
 main->VSSetShader(prevVS,nullptr,0);
 main->PSSetShader(prevPS,nullptr,0);
 main->GSSetShader(prevGS,nullptr,0);
 main->PSSetConstantBuffers(0,1,&prevCB);
 main->IAGetInputLayout(&prevIL);
 main->IASetPrimitiveTopology(prevTopo);

 drop(prevRTV);drop(prevDSV);drop(prevBlend);drop(prevRS);drop(prevDS);
 drop(prevVS);drop(prevPS);drop(prevGS);drop(prevCB);drop(prevIL);
 drop(target);drop(main);
 return true;
}
