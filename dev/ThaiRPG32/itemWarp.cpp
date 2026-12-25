#include <d3d11.h>
#include <dxgi1_2.h>
#include <stdio.h>
#include <assert.h>
extern "C" void ItemDetailsText(const void*,const wchar_t*,size_t,float,float);
extern "C" void* MakeMod();
extern "C" int locateItemCard(IDXGISwapChain*,int,float*);
#define OK(x) if(FAILED(x)){printf("failed %d\n",__LINE__);return 1;}
int main(){
 ID3D11Device*d;ID3D11DeviceContext*c;
 OK(D3D11CreateDevice(NULL,D3D_DRIVER_TYPE_WARP,NULL,0,NULL,0,D3D11_SDK_VERSION,&d,NULL,&c))
 IDXGIFactory2*f;OK(CreateDXGIFactory1(IID_PPV_ARGS(&f)))
 DXGI_SWAP_CHAIN_DESC1 s={};s.Width=1920;s.Height=1080;s.Format=DXGI_FORMAT_B8G8R8A8_UNORM;s.SampleDesc.Count=1;s.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;s.BufferCount=2;s.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
 IDXGISwapChain1*swap;OK(f->CreateSwapChainForComposition(d,&s,NULL,&swap))
 ID3D11Texture2D*b;OK(swap->GetBuffer(0,IID_PPV_ARGS(&b)))
 static unsigned img[1080][1920];FILE*fp=fopen("dev/ThaiRPG32/croissant.raw","rb");assert(fp);fread(img,1,sizeof img,fp);fclose(fp);
 c->UpdateSubresource(b,0,NULL,img,7680,0);
 float card[4];printf("locate %d\n",locateItemCard(swap,22,card));
 for(int i=0;i<20;i++){assert(locateItemCard(swap,22,card)==1);Sleep(4);}
 assert(locateItemCard(swap,-1,card)==0);
 void*m=MakeMod();void**vt=*(void***)m;
 ((void(*)(void*))vt[0])(m);
 ItemDetailsText(NULL,L"Pets",4,0,0);
 ItemDetailsText(NULL,L"Croissant",9,0,0);
 ItemDetailsText(NULL,L"WhiteChocolateBar",17,0,0);
 ItemDetailsText(NULL,L"Croissant",9,0,0);
 // Safeguard: even if game leaves scissor clipping active (tiny 1x1 rect), card must still draw and restore scissor!
 D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_BACK;rd.ScissorEnable=TRUE;
 ID3D11RasterizerState *scRS=nullptr;OK(d->CreateRasterizerState(&rd,&scRS))
 D3D11_RECT tinySc={0,0,1,1};
 c->RSSetState(scRS);c->RSSetScissorRects(1,&tinySc);
 ((void(*)(void*,void*,UINT,UINT))vt[10])(m,swap,0,0);
 ID3D11RasterizerState *afterRS=nullptr;c->RSGetState(&afterRS);
 UINT afterNsc=1;D3D11_RECT afterSc={};c->RSGetScissorRects(&afterNsc,&afterSc);
 assert(afterRS==scRS && afterNsc==1 && afterSc.right==1 && afterSc.bottom==1);
 if(afterRS)afterRS->Release();scRS->Release();
 D3D11_TEXTURE2D_DESC desc;b->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.BindFlags=desc.MiscFlags=0;
 ID3D11Texture2D*t;OK(d->CreateTexture2D(&desc,NULL,&t))
 c->CopyResource(t,b);D3D11_MAPPED_SUBRESOURCE map;
 OK(c->Map(t,0,D3D11_MAP_READ,0,&map))
 int diff=0,outside=0;
 for(int y=0;y<1080;y++)for(int x=0;x<1920;x++)if(((*(unsigned*)((BYTE*)map.pData+y*map.RowPitch+4*x))^img[y][x])&0xffffff){
 if(x>=510&&x<705&&y>270&&y<465)diff++;else outside++;}
 printf("changed inside %d outside %d\n",diff,outside);return diff>100 && !outside?0:2;
}
