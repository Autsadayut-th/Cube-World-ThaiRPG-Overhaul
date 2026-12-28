// Standalone D3D11 WARP test. No game or game files required.
#include "../src/Overlay.cpp"
#include <assert.h>
#include <stdio.h>
#ifdef FLOAT_BENCH
extern "C" void benchFrame(void*,unsigned);
static void benchmark(IDXGISwapChain *swap,ID3D11Device *dev,ID3D11DeviceContext *ctx,UINT width,UINT height){
    ctx->ClearState();
    assert(SUCCEEDED(swap->ResizeBuffers(1,width,height,DXGI_FORMAT_UNKNOWN,0)));
    ID3D11Query *done=nullptr;
    D3D11_QUERY_DESC desc={D3D11_QUERY_EVENT,0};
    assert(SUCCEEDED(dev->CreateQuery(&desc,&done)));
    LARGE_INTEGER hz,a,b;
    QueryPerformanceFrequency(&hz);
    for(int run=0;run<2;run++){
        QueryPerformanceCounter(&a);
        for(int i=0;i<120;i++)benchFrame(swap,i);
        ctx->End(done);ctx->Flush();
        HRESULT hr;
        while((hr=ctx->GetData(done,nullptr,0,0))==S_FALSE)Sleep(0);
        assert(hr==S_OK);
        QueryPerformanceCounter(&b);
        if(run)printf("WARP %ux%u average %.4f ms/frame (120 frames)\n",width,height,
            1000.*(b.QuadPart-a.QuadPart)/(120.*hz.QuadPart));
    }
    drop(done);
}
#endif
int main(){
    HWND win=CreateWindowW(L"STATIC",L"ThaiRPG test",WS_POPUP,0,0,320,180,NULL,NULL,NULL,NULL);
    assert(win);
    DXGI_SWAP_CHAIN_DESC sd={};
    sd.BufferDesc.Width=320;sd.BufferDesc.Height=180;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=1;
    sd.OutputWindow=win;sd.Windowed=TRUE;
    IDXGISwapChain *swap=nullptr;ID3D11Device *dev=nullptr;ID3D11DeviceContext *ctx=nullptr;
    HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
        D3D11_SDK_VERSION,&sd,&swap,&dev,nullptr,&ctx);
    assert(SUCCEEDED(hr));
    ID3D11Texture2D *back=nullptr,*read=nullptr;
    assert(SUCCEEDED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back)));
    D3D11_TEXTURE2D_DESC desc;back->GetDesc(&desc);
    desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    assert(SUCCEEDED(dev->CreateTexture2D(&desc,nullptr,&read)));
    ID3D11RenderTargetView *rt=nullptr;assert(SUCCEEDED(dev->CreateRenderTargetView(back,nullptr,&rt)));
    static unsigned pixels[FT_WIDTH*FT_HEIGHT*FT_SLOTS];
    for(int i=0;i<FT_WIDTH*FT_HEIGHT;i++)pixels[2*FT_WIDTH*FT_HEIGHT+i]=0xffffffff;
    FloatQuad q={0,0,1,2};
    for(int pass=0;pass<2;pass++){
        float clear[4]={};ctx->ClearRenderTargetView(rt,clear);
        q.alpha=pass?.5f:1.f;
        assert(paintFloatAtlas(swap,pixels,!pass,&q,1));
        ctx->CopyResource(read,back);
        D3D11_MAPPED_SUBRESOURCE mr={};assert(SUCCEEDED(ctx->Map(read,0,D3D11_MAP_READ,0,&mr)));
        int v=((BYTE*)mr.pData)[90*mr.RowPitch+160*4];
        assert(abs(v-(pass?128:255))<=1);
        ctx->Unmap(read,0);
    }
    drop(rt);drop(read);drop(back);
#ifdef FLOAT_BENCH
    benchmark(swap,dev,ctx,1920,1080);
    benchmark(swap,dev,ctx,3840,2160);
#endif
    textSurf.clear();gpu.clear();drop(ctx);drop(swap);drop(dev);DestroyWindow(win);
    puts("PASS WARP atlas row selection, caching and 50% alpha readback");
}
