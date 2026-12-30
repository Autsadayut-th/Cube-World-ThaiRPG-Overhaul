// clang++ tests/combat-fx.cpp -ld3d11 -ld3dcompiler -o fx-test.exe
// No window, game or swap chain required. Optional argument writes raw RGBA tiles.
#include <d3d11.h>
#include <d3dcompiler.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/CombatFxShader.h"
static ID3DBlob *compile(const char *src,const char *entry,const char *profile){
    ID3DBlob *code=nullptr,*err=nullptr;
    HRESULT hr=D3DCompile(src,strlen(src),nullptr,nullptr,nullptr,entry,profile,0,0,&code,&err);
    if(err){fprintf(stderr,"%s",(const char*)err->GetBufferPointer());err->Release();}
    assert(SUCCEEDED(hr));return code;
}
int main(int argc,char **argv){
    ID3D11Device *dev=nullptr;ID3D11DeviceContext *ctx=nullptr;
    assert(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
        D3D11_SDK_VERSION,&dev,nullptr,&ctx)));
    const char *vs="struct V{float4 pos:SV_Position;float2 uv:TEXCOORD;};"
        "V vertex(uint i:SV_VertexID){V o;o.uv=float2((i<<1)&2,i&2);o.pos=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;}";
    auto code=compile(vs,"vertex","vs_4_0");
    ID3D11VertexShader *vertex=nullptr;
    assert(SUCCEEDED(dev->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&vertex)));
    code->Release();
    ctx->VSSetShader(vertex,nullptr,0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D11_BUFFER_DESC bd={};bd.ByteWidth=32;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ID3D11Buffer *cb=nullptr;
    assert(SUCCEEDED(dev->CreateBuffer(&bd,nullptr,&cb)));
    ctx->PSSetConstantBuffers(0,1,&cb);
    D3D11_TEXTURE2D_DESC td={};td.Width=td.Height=240;td.ArraySize=td.MipLevels=td.SampleDesc.Count=1;
    td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.BindFlags=D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D *tex=nullptr,*stage=nullptr;
    assert(SUCCEEDED(dev->CreateTexture2D(&td,nullptr,&tex)));
    td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;td.Usage=D3D11_USAGE_STAGING;
    assert(SUCCEEDED(dev->CreateTexture2D(&td,nullptr,&stage)));
    ID3D11RenderTargetView *rt=nullptr;
    assert(SUCCEEDED(dev->CreateRenderTargetView(tex,nullptr,&rt)));
    ctx->OMSetRenderTargets(1,&rt,nullptr);
    D3D11_VIEWPORT vp={0,0,240,240,0,1};ctx->RSSetViewports(1,&vp);
    FILE *out=argc>1?fopen(argv[1],"wb"):nullptr;
    const float rgb[][3]={{1,.38f,.14f},{.22f,.96f,.56f},{.48f,.62f,1},{.96f,.22f,.58f},{1,.85f,.24f}};
    for(int mode=0;mode<3;mode++){
        code=compile(combatFxSource,mode==2?"motionPixel":mode?"impactPixel":"fxPixel","ps_4_0");
        ID3D11PixelShader *ps=nullptr;
        assert(SUCCEEDED(dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&ps)));
        code->Release();ctx->PSSetShader(ps,nullptr,0);
        for(int i=0;i<(mode==2?4:mode?6:5);i++)for(int frame=0;frame<4;frame++){
            const float times[]={.04f,.23f,.49f,1.f};
            float t=times[frame],args[8]={};
            if(mode==2){
                const float colors[][3]={{.32f,.8f,1},{.33f,.95f,.75f},{.87f,.45f,1},{1,.22f,.13f}};
                memcpy(args,colors[i],12);args[3]=.96f;args[4]=32.f+i;args[5]=t;
                args[6]=i==3?.47f:i==2?1.f:.8f;args[7]=-.6f;
            }else if(mode){args[0]=i==5?15.f:float(1<<i);args[1]=t;args[2]=.92f;}
            else{memcpy(args,rgb[i],12);args[3]=1;args[4]=1-t;args[5]=.48f*(1-t);args[6]=t;args[7]=i+1+t;}
            ctx->UpdateSubresource(cb,0,nullptr,args,0,0);
            ctx->Draw(3,0);
            ctx->CopyResource(stage,tex);
            D3D11_MAPPED_SUBRESOURCE data={};
            assert(SUCCEEDED(ctx->Map(stage,0,D3D11_MAP_READ,0,&data)));
            unsigned visible=0;
            for(int y=0;y<240;y++){
                auto row=(unsigned char*)data.pData+y*data.RowPitch;
                for(int x=0;x<240;x++)visible+=row[4*x+3]>10;
                if(out&&frame==1&&i<5)fwrite(row,4,240,out);
            }
            ctx->Unmap(stage,0);
            assert(frame==3&&(mode!=2||i==2)?visible==0:visible>20);
        }
        ps->Release();
    }
    if(out)fclose(out);
    ctx->ClearState();rt->Release();stage->Release();tex->Release();cb->Release();vertex->Release();
    ctx->Release();dev->Release();
    puts("PASS D3D11 WARP: 60 draws, glow, arrows, slash, boss warning, five skill styles, four elements, crit, combined, fade");
}
