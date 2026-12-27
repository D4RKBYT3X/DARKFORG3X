#include <windows.h>
#include <dxgi1_4.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <chrono>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
using Microsoft::WRL::ComPtr;
using Clock=std::chrono::steady_clock;
constexpr UINT W=1920,H=1080;
constexpr UINT64 MiB=1048576, margin=768*MiB, limit=5120*MiB;
#define TRY(x) do{HRESULT result=(x);if(FAILED(result))throw std::string(#x)+" HRESULT "+std::to_string((unsigned)result);}while(0)
#include "Scene.h"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
 bool smoke=wcscmp(args,L"--window-check")==0;bool test=wcscmp(args,L"--check")==0;
 std::ofstream log("renderer.log");
 try{
 ComPtr<IDXGIFactory2> factory;
 TRY(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
 ComPtr<IDXGIAdapter1> adapter;
 DXGI_ADAPTER_DESC1 desc{};
 for(UINT i=0;;i++){
  TRY(factory->EnumAdapters1(i,adapter.ReleaseAndGetAddressOf()));
  TRY(adapter->GetDesc1(&desc));
  if(!(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&desc.VendorId==0x10de)break;
 }
 ComPtr<IDXGIAdapter3> memory;TRY(adapter.As(&memory));
 ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;
 D3D_FEATURE_LEVEL feature=D3D_FEATURE_LEVEL_11_0;
 TRY(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,0,&feature,1,D3D11_SDK_VERSION,&dev,nullptr,&ctx));
 DXGI_QUERY_VIDEO_MEMORY_INFO info{};
 auto check=[&](){
  TRY(memory->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info));
  auto cap=(std::min)(limit,info.Budget>margin?info.Budget-margin:0ull);
  if(info.CurrentUsage+W*H*4ull*3>cap)throw std::string("Margem de VRAM insuficiente.");
 };
 check();
 log<<"D3D11 FL 11.0 | NVIDIA device "<<desc.DeviceId<<" | "<<W<<"x"<<H<<" | DXGI budget MiB "<<info.Budget/MiB<<"\n";
 HWND win=nullptr;
 ComPtr<IDXGISwapChain1> swap;
 if(!test){
  WNDCLASSW wc{};wc.lpfnWndProc=windowProc;wc.hInstance=instance;wc.lpszClassName=L"DFRender";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
  RegisterClassW(&wc);
  win=CreateWindowW(wc.lpszClassName,L"DARKFORG3X  /  Direct3D 11   -   Esc para sair",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,980,590,nullptr,nullptr,instance,nullptr);
  if(!win)throw std::string("Falha ao criar janela.");
  DXGI_SWAP_CHAIN_DESC1 sc{};sc.Width=W;sc.Height=H;sc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
  TRY(factory->CreateSwapChainForHwnd(dev.Get(),win,&sc,nullptr,nullptr,&swap));
  if(!smoke)ShowWindow(win,SW_SHOW);
 }
 D3D11_TEXTURE2D_DESC td{};td.Width=W;td.Height=H;td.MipLevels=td.ArraySize=td.SampleDesc.Count=1;td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.BindFlags=D3D11_BIND_RENDER_TARGET;
 ComPtr<ID3D11Texture2D> target,read;
 if(test){
  TRY(dev->CreateTexture2D(&td,nullptr,&target));
  td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
  TRY(dev->CreateTexture2D(&td,nullptr,&read));
 }else TRY(swap->GetBuffer(0,IID_PPV_ARGS(&target)));
 ComPtr<ID3D11RenderTargetView> view;TRY(dev->CreateRenderTargetView(target.Get(),nullptr,&view));
 auto compile=[&](const char* entry,const char* model){
  ComPtr<ID3DBlob> blob,err;HRESULT hr=D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,entry,model,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&blob,&err);
  if(err)log<<(char*)err->GetBufferPointer();TRY(hr);return blob;
 };
 auto v=compile("vs","vs_5_0"),p=compile("ps","ps_5_0");
 ComPtr<ID3D11VertexShader> vs;ComPtr<ID3D11PixelShader> ps;
 TRY(dev->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
 TRY(dev->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
 D3D11_BUFFER_DESC bd{};bd.ByteWidth=16;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
 ComPtr<ID3D11Buffer> params;TRY(dev->CreateBuffer(&bd,nullptr,&params));
 D3D11_VIEWPORT vp{0,0,float(W),float(H),0,1};ctx->RSSetViewports(1,&vp);
 ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);ctx->PSSetConstantBuffers(0,1,params.GetAddressOf());
 auto start=Clock::now(),next=start;unsigned first=0;
 for(unsigned i=0;;++i){
  MSG msg{};while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)return 0;TranslateMessage(&msg);DispatchMessage(&msg);}
  if(!test&&IsIconic(win)){WaitMessage();next=Clock::now();continue;}
  if(i%60==0)check();
  float data[4]={test?i/30.f:std::chrono::duration<float>(Clock::now()-start).count()};
  ctx->UpdateSubresource(params.Get(),0,nullptr,data,0,0);
  ctx->OMSetRenderTargets(1,view.GetAddressOf(),nullptr);ctx->Draw(3,0);
  if(test){
   if(i!=0&&i!=60)continue;
   ctx->CopyResource(read.Get(),target.Get());D3D11_MAPPED_SUBRESOURCE map{};
   TRY(ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&map));
   unsigned hash=2166136261u;
   for(UINT y=0;y<H;y+=8)for(UINT x=0;x<W;x+=8)hash=(hash^((unsigned*)((char*)map.pData+y*map.RowPitch))[x])*16777619u;
   ctx->Unmap(read.Get(),0);log<<"frame "<<i<<" hash "<<hash<<"\n";
   if(i==0){first=hash;continue;}
   if(hash==first)throw std::string("Quadros identicos.");
   log<<"PASS | DXGI local usage MiB "<<info.CurrentUsage/MiB<<"\n";return 0;
  }
  TRY(swap->Present(1,0));
  next+=std::chrono::microseconds(33333);
  auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(next-Clock::now()).count();
  if(ms>0)Sleep((DWORD)ms);
  if(smoke&&i==59){log<<"PRESENT OK | elapsed ms "<<std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count()<<"\n";return 0;}
  if(ms< -33)next=Clock::now();
 }
 }catch(const std::string& error){log<<error<<"\n";if(!test&&!smoke)MessageBoxA(nullptr,error.c_str(),"DARKFORG3X",MB_ICONERROR);return 1;}
}
