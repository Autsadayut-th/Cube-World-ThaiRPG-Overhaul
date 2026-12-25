#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <d3d11.h>
#include <d3dcompiler.h>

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

struct ItemGpu {
 ID3D11Device* dev=nullptr;
 ID3D11VertexShader* vs=nullptr;
 ID3D11PixelShader* ps=nullptr;
 ID3D11BlendState* blend=nullptr;
 ID3D11RasterizerState* raster=nullptr;
 ID3D11DepthStencilState* depth=nullptr;
 bool ready=false;
 void clear(){
    drop(depth);drop(raster);drop(blend);drop(vs);drop(ps);drop(dev);
    ready=false;
 }
 bool init(ID3D11Device *d){
    clear(); dev=d; dev->AddRef();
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

    ready=true;return true;
 }
};

struct ScanCache {
 ID3D11Device* dev=nullptr;
 ID3D11Texture2D* stage=nullptr;
 ID3D11Texture2D* resolved=nullptr;
 UINT sw=0,sh=0,rw=0,rh=0;
 DXGI_FORMAT sfmt=DXGI_FORMAT_UNKNOWN,rfmt=DXGI_FORMAT_UNKNOWN;
 void clear(){drop(stage);drop(resolved);drop(dev);sw=sh=rw=rh=0;sfmt=rfmt=DXGI_FORMAT_UNKNOWN;}
 bool ensure(ID3D11Device *d,UINT w,UINT h,UINT fullW,UINT fullH,DXGI_FORMAT fmt,bool needResolve){
    if(dev!=d){clear();dev=d;dev->AddRef();}
    if(!stage || sw!=w || sh!=h || sfmt!=fmt){
        drop(stage);sw=sh=0;sfmt=DXGI_FORMAT_UNKNOWN;
        D3D11_TEXTURE2D_DESC td={};
        td.Width=w;td.Height=h;td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;
        td.Format=fmt;td.Usage=D3D11_USAGE_STAGING;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        if(FAILED(dev->CreateTexture2D(&td,nullptr,&stage)))return false;
        sw=w;sh=h;sfmt=fmt;
    }
    if(needResolve){
        if(!resolved || rw!=fullW || rh!=fullH || rfmt!=fmt){
            drop(resolved);rw=rh=0;rfmt=DXGI_FORMAT_UNKNOWN;
            D3D11_TEXTURE2D_DESC td={};
            td.Width=fullW;td.Height=fullH;td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;
            td.Format=fmt;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            if(FAILED(dev->CreateTexture2D(&td,nullptr,&resolved)))return false;
            rw=fullW;rh=fullH;rfmt=fmt;
        }
    }else if(resolved){
        drop(resolved);rw=rh=0;rfmt=DXGI_FORMAT_UNKNOWN;
    }
    return true;
 }
};

static ItemGpu gpu;
static Surface guideSurf,cardSurf;
static ScanCache scanCache;

static void resetAllGpu(){
 guideSurf.clear();cardSurf.clear();scanCache.clear();gpu.clear();
}

extern "C" bool paintOverlay(IDXGISwapChain *swap,const void *pixels,int w,int h,int dirty,const float *card){
 if(!swap||!pixels||w<=0||h<=0)return false;
 ID3D11Device *d=nullptr;
 if(FAILED(swap->GetDevice(__uuidof(ID3D11Device),(void**)&d))||!d)return false;
 if(gpu.dev!=d||!gpu.ready){resetAllGpu();gpu.init(d);}
 drop(d);
 if(!gpu.ready)return false;

 Surface &surf=card?cardSurf:guideSurf;
 if(!surf.ensure(gpu.dev,w,h))return false;

 ID3D11Texture2D *back=nullptr;
 if(FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back))||!back){resetAllGpu();return false;}
 D3D11_TEXTURE2D_DESC desc;back->GetDesc(&desc);
 if(desc.Width<32||desc.Height<32){drop(back);return true;}
 ID3D11RenderTargetView *target=nullptr;
 HRESULT hr=gpu.dev->CreateRenderTargetView(back,nullptr,&target);drop(back);
 if(FAILED(hr)||!target){resetAllGpu();return false;}

 float scale=fminf(1.f,fminf((desc.Width-8.f)/w,(desc.Height-8.f)/h));
 if(scale<=0.f){drop(target);return false;}
 float x=fmaxf(0,desc.Width-w*scale-14),y=fmaxf(0,(float)(int)((desc.Height-h*scale)*0.79));
 D3D11_VIEWPORT vp={x,y,w*scale,h*scale,0,1};
 if(card){
    if(card[2]<=1.f||card[3]<=1.f){drop(target);return false;}
    vp={card[0],card[1],card[2],card[3],0,1};
 }

 ID3D11DeviceContext *main=nullptr;
 gpu.dev->GetImmediateContext(&main);
 if(!main){drop(target);return false;}
 if(dirty||!surf.uploaded){
    main->UpdateSubresource(surf.tex,0,nullptr,pixels,w*4,0);
    surf.uploaded=true;
 }

 // Draw on immediate context with full state save/restore so game scissor/depth/cull states never clip the card.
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
 main->RSSetViewports(1,&vp);
 main->IASetInputLayout(nullptr);
 main->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 main->VSSetShader(gpu.vs,nullptr,0);
 main->PSSetShader(gpu.ps,nullptr,0);
 main->GSSetShader(nullptr,nullptr,0);
 main->PSSetShaderResources(0,1,&surf.view);
 main->Draw(3,0);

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

#include "ItemTipFrame.h"
extern "C" int locateItemCard(IDXGISwapChain *swap,int id,float *out){
    static int last=-1,sw,sh,status;static POINT prev;static ULONGLONG next,scan,confirmed;static TipFrame frame;
    if(id<0 || !swap || !out){last=-1;frame={};confirmed=0;return 0;}
    POINT pt={};GetCursorPos(&pt);
    ID3D11Texture2D *back=nullptr;
    if(FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back))||!back)return 0;
    D3D11_TEXTURE2D_DESC d;back->GetDesc(&d);
    int w=(int)d.Width,h=(int)d.Height;
    if(w<160||h<120){drop(back);return 0;}

    ULONGLONG now=GetTickCount64();
    bool changed=last!=id || w!=sw || h!=sh;
    bool moved=abs(pt.x-prev.x)>3 || abs(pt.y-prev.y)>3;
    // Keep drawing the last confirmed card between scans for the same item.
    if(changed || now>=next || (moved && now>=scan)){
        TipFrame prior=frame;
        last=id;sw=w;sh=h;prev=pt;frame={};next=now+55;scan=now+32;
        status=-100-(int)d.Format;
        if(((d.Format>=DXGI_FORMAT_R8G8B8A8_UNORM && d.Format<=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) ||
             d.Format==DXGI_FORMAT_B8G8R8X8_UNORM || d.Format==DXGI_FORMAT_B8G8R8A8_UNORM || d.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB)){
            // The game cursor can move independently of the OS pointer.
            int l=max(0,w/2-max(800,h)),t=0,r=min(w,w/2+max(800,h)),b=h;
            if(r>l && b>t){
                ID3D11Device *dev=nullptr;back->GetDevice(&dev);
                status=-2;
                if(dev){
                    ID3D11DeviceContext *ctx=nullptr;dev->GetImmediateContext(&ctx);
                    bool needResolve=(d.SampleDesc.Count>1);
                    if(ctx && scanCache.ensure(dev,(UINT)(r-l),(UINT)(b-t),d.Width,d.Height,d.Format,needResolve)){
                        D3D11_BOX area={(UINT)l,(UINT)t,0,(UINT)r,(UINT)b,1};
                        if(needResolve && scanCache.resolved){
                            ctx->ResolveSubresource(scanCache.resolved,0,back,0,d.Format);
                        }
                        ctx->CopySubresourceRegion(scanCache.stage,0,0,0,0,(needResolve && scanCache.resolved)?scanCache.resolved:back,0,&area);
                        status=-4;
                        D3D11_MAPPED_SUBRESOURCE map={};
                        if(SUCCEEDED(ctx->Map(scanCache.stage,0,D3D11_MAP_READ,0,&map))){
                            status=0;
                            if(map.pData && map.RowPitch>=(UINT)((r-l)*4)){
                                frame=detectTip((const unsigned char*)map.pData,(int)map.RowPitch,r-l,b-t,pt.x-l,pt.y-t);
                            }
                            ctx->Unmap(scanCache.stage,0);
                            if(frame.w){frame.x+=l;frame.y+=t;confirmed=now;next=now+110;}
                        }
                    }else{
                        status=-3;
                    }
                    drop(ctx);
                    drop(dev);
                }
            }
        }
        if(!frame.w && !changed && now-confirmed<180)frame=prior;
    }
    drop(back);
    if(!frame.w)return status;
    out[0]=frame.x+frame.w*.02f;out[1]=frame.y+frame.h*.19f;
    out[2]=frame.w*.52f;out[3]=frame.h*.75f;
    return 1;
}
