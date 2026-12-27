#include "Bridge.h"
#include "Compatibility.h"
#include <memory>
#include <windows.h>
#include <dxgi1_4.h>
#include <d3d12.h>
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
#include "Texture.h"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
 bool smoke=*args!=0;bool test=false;
 std::ofstream log("renderer12.log");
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
 ComPtr<ID3D12Device> dev;
 TRY(D3D12XboxCreateDevice(adapter.Get(),nullptr,IID_PPV_ARGS(&dev)));
 DXGI_QUERY_VIDEO_MEMORY_INFO info{};
 auto budget=[&](UINT64 needed){
  TRY(memory->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info));
  if(info.Budget<=margin||info.CurrentUsage+needed>(std::min)(limit,info.Budget-margin))
   throw std::string("Margem de VRAM insuficiente.");
 };
 budget(32*MiB);
 log<<"D3D12 1920x1080 | NVIDIA "<<desc.DeviceId<<" | budget MiB "<<info.Budget/MiB<<std::endl;
 D3D12_COMMAND_QUEUE_DESC q{};
 ComPtr<ID3D12CommandQueue> queue;TRY(dev->CreateCommandQueue(&q,IID_PPV_ARGS(&queue)));
 if(smoke){
  df::testTexture(dev.Get(),queue.Get(),257,129,DXGI_FORMAT_R8G8B8A8_UNORM,log);
  df::testTexture(dev.Get(),queue.Get(),1024,512,DXGI_FORMAT_BC1_UNORM,log);
  df::testTexture(dev.Get(),queue.Get(),512,512,DXGI_FORMAT_BC7_UNORM,log);
  df::testTexture(dev.Get(),queue.Get(),1920,1080,DXGI_FORMAT_R8G8B8A8_UNORM,log);
 }
 WNDCLASSW wc{};wc.lpfnWndProc=windowProc;wc.hInstance=instance;wc.lpszClassName=L"DF12";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 RegisterClassW(&wc);
 HWND win=CreateWindowW(wc.lpszClassName,L"DARKFORG3X / Direct3D 12",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,980,590,nullptr,nullptr,instance,nullptr);
 if(!win)throw std::string("Falha ao criar janela.");
 DXGI_SWAP_CHAIN_DESC1 sc{};sc.Width=W;sc.Height=H;sc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
 ComPtr<IDXGISwapChain1> base;ComPtr<IDXGISwapChain3> swap;
 TRY(factory->CreateSwapChainForHwnd(queue.Get(),win,&sc,nullptr,nullptr,&base));TRY(base.As(&swap));
 D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;hd.NumDescriptors=2;
 ComPtr<ID3D12DescriptorHeap> heap;TRY(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&heap)));
 ComPtr<ID3D12Resource> buffers[2];
 D3D12_CPU_DESCRIPTOR_HANDLE views[2];
 for(UINT j=0;j<2;j++){
  TRY(swap->GetBuffer(j,IID_PPV_ARGS(&buffers[j])));
  views[j]=heap->GetCPUDescriptorHandleForHeapStart();views[j].ptr+=j*dev->GetDescriptorHandleIncrementSize(hd.Type);
  dev->CreateRenderTargetView(buffers[j].Get(),nullptr,views[j]);
 }
 D3D12_ROOT_PARAMETER param{};param.ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;param.Constants.Num32BitValues=4;
 D3D12_ROOT_SIGNATURE_DESC rd{};rd.NumParameters=1;rd.pParameters=&param;
 ComPtr<ID3DBlob> data;TRY(df::serialize(rd,&data));
 ComPtr<ID3D12RootSignature> root;TRY(dev->CreateRootSignature(0,data->GetBufferPointer(),data->GetBufferSize(),IID_PPV_ARGS(&root)));
 auto release=[](void* p){XMemFreeDefault(p,0);};std::unique_ptr<void,decltype(release)> source(XMemAllocDefault(sizeof(shader),0),release);
 if(!source)throw std::string("Sem memoria para shader.");
 memcpy(source.get(),shader,sizeof(shader));
 auto compile=[&](const char* entry,const char* model){
  ComPtr<ID3DBlob> blob,err;
  HRESULT hr=D3DCompile(source.get(),sizeof(shader)-1,nullptr,nullptr,nullptr,entry,model,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&blob,&err);
  if(err)log<<(char*)err->GetBufferPointer();TRY(hr);return blob;
 };
 auto v=compile("vs","vs_5_0"),p=compile("ps","ps_5_0");
 source.reset();
 DfStats stats{};
 if(!DfGetStats(&stats)||stats.blocks)throw std::string("Falha ao liberar shader.");
 log<<"Backend RAM peak bytes "<<stats.peak<<" | live blocks "<<stats.blocks<<std::endl;
 D3D12_GRAPHICS_PIPELINE_STATE_DESC ps{};ps.pRootSignature=root.Get();
 ps.VS={v->GetBufferPointer(),v->GetBufferSize()};ps.PS={p->GetBufferPointer(),p->GetBufferSize()};
 ps.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;ps.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;ps.RasterizerState.DepthClipEnable=TRUE;
 ps.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
 ps.SampleMask=UINT_MAX;ps.SampleDesc.Count=1;ps.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;ps.NumRenderTargets=1;ps.RTVFormats[0]=sc.Format;
 ComPtr<ID3D12PipelineState> state;TRY(dev->CreateGraphicsPipelineState(&ps,IID_PPV_ARGS(&state)));
 ComPtr<ID3D12CommandAllocator> alloc;TRY(dev->CreateCommandAllocator(q.Type,IID_PPV_ARGS(&alloc)));
 ComPtr<ID3D12GraphicsCommandList> cmd;TRY(dev->CreateCommandList(0,q.Type,alloc.Get(),state.Get(),IID_PPV_ARGS(&cmd)));TRY(cmd->Close());
 ComPtr<ID3D12Fence> fence;TRY(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));
 HANDLE done=CreateEvent(nullptr,FALSE,FALSE,nullptr);if(!done)throw std::string("CreateEvent");
 D3D12_VIEWPORT vp{0,0,float(W),float(H),0,1};D3D12_RECT rect{0,0,W,H};
 if(!smoke)ShowWindow(win,SW_SHOW);
 HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_ALL_ACCESS);
 auto start=Clock::now(),next=start,prev=start;std::vector<double> dt;
 for(UINT64 i=1;;i++){
  MSG msg{};while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){if(timer)CloseHandle(timer);CloseHandle(done);return 0;}TranslateMessage(&msg);DispatchMessage(&msg);}
  if(IsIconic(win)){WaitMessage();next=prev=Clock::now();dt.clear();continue;}
  if(i%30==1)budget(0);
  UINT j=swap->GetCurrentBackBufferIndex();
  TRY(alloc->Reset());TRY(cmd->Reset(alloc.Get(),state.Get()));
  cmd->SetGraphicsRootSignature(root.Get());
  float values[4]={std::chrono::duration<float>(Clock::now()-start).count()};
  cmd->SetGraphicsRoot32BitConstants(0,4,values,0);
  D3D12_RESOURCE_BARRIER barrier{};barrier.Transition.pResource=buffers[j].Get();
  barrier.Transition.StateBefore=D3D12_RESOURCE_STATE_PRESENT;barrier.Transition.StateAfter=D3D12_RESOURCE_STATE_RENDER_TARGET;
  cmd->ResourceBarrier(1,&barrier);cmd->RSSetViewports(1,&vp);cmd->RSSetScissorRects(1,&rect);
  cmd->OMSetRenderTargets(1,&views[j],FALSE,nullptr);
  cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cmd->DrawInstanced(3,1,0,0);
  std::swap(barrier.Transition.StateBefore,barrier.Transition.StateAfter);cmd->ResourceBarrier(1,&barrier);
  TRY(cmd->Close());ID3D12CommandList* lists[]={cmd.Get()};queue->ExecuteCommandLists(1,lists);
  TRY(swap->Present(1,0));TRY(queue->Signal(fence.Get(),i));
  if(fence->GetCompletedValue()<i){TRY(fence->SetEventOnCompletion(i,done));if(WaitForSingleObject(done,5000)!=WAIT_OBJECT_0)throw std::string("GPU timeout");}
  TRY(dev->GetDeviceRemovedReason());
  auto now=Clock::now();
  if(i>1)dt.push_back(std::chrono::duration<double,std::milli>(now-prev).count());
  prev=now;
  if(dt.size()==30){
   double total=0;for(double ms:dt)total+=ms;
   char title[200];sprintf_s(title,"DARKFORG3X  /  D3D12    %.1f FPS    %.2f ms    pico %.2f ms    DXGI %.1f MiB    Esc",30000/total,total/30,*std::max_element(dt.begin(),dt.end()),double(info.CurrentUsage)/MiB);
   SetWindowTextA(win,title);log<<title<<std::endl;dt.clear();
  }
  if(smoke&&i==301){if(timer)CloseHandle(timer);CloseHandle(done);log<<"PASS 301 frames"<<std::endl;return 0;}
  next+=std::chrono::microseconds(33333);
  auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(next-Clock::now()).count();
  auto ticks=std::chrono::duration_cast<std::chrono::nanoseconds>(next-Clock::now()).count()/100;
  LARGE_INTEGER due{};due.QuadPart=-ticks;
  if(ticks>0&&timer&&SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE))WaitForSingleObject(timer,100);
  else if(ms>0)Sleep((DWORD)ms);else if(ms< -33)next=Clock::now();
 }
 }catch(const std::string& error){log<<error<<std::endl;if(!smoke)MessageBoxA(nullptr,error.c_str(),"DARKFORG3X",MB_ICONERROR);return 1;}
}