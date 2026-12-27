#pragma once
namespace df {
struct TextureLayout {
 D3D12_RESOURCE_DESC desc{};
 D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
 UINT rows=0;
 UINT64 bytesPerRow=0,size=0;
 TextureLayout(ID3D12Device* dev,UINT width,UINT height,DXGI_FORMAT format){
  if(!width||!height||width>16384||height>16384)throw std::string("Dimensoes invalidas");
  desc.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;desc.Width=width;desc.Height=height;
  desc.MipLevels=desc.DepthOrArraySize=desc.SampleDesc.Count=1;
  desc.Format=format;desc.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;
  dev->GetCopyableFootprints(&desc,0,1,0,&footprint,&rows,&bytesPerRow,&size);
  if(!rows||!size||size>8*MiB||bytesPerRow>footprint.Footprint.RowPitch)
   throw std::string("Layout fora do limite do teste");
 }
};
inline void testTexture(ID3D12Device* dev,ID3D12CommandQueue* queue,UINT w,UINT h,DXGI_FORMAT fmt,std::ostream& log){
 TextureLayout layout(dev,w,h,fmt);
 auto resource=[&](D3D12_HEAP_TYPE type,D3D12_RESOURCE_STATES state){
  D3D12_HEAP_PROPERTIES props{};props.Type=type;props.CreationNodeMask=props.VisibleNodeMask=1;
  auto d=layout.desc;
  if(type!=D3D12_HEAP_TYPE_DEFAULT){
   d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Format=DXGI_FORMAT_UNKNOWN;
   d.Width=layout.size;d.Height=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  }
  ComPtr<ID3D12Resource> r;
  TRY(dev->CreateCommittedResource(&props,D3D12_HEAP_FLAG_NONE,&d,state,nullptr,IID_PPV_ARGS(&r)));return r;
 };
 auto src=resource(D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ);
 auto tex=resource(D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COPY_DEST);
 auto dst=resource(D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST);
 D3D12_RANGE empty{0,0};void* ptr=nullptr;
 auto pattern=[](UINT x,UINT y){return BYTE((x*13+y*73)^(x>>4));};
 UINT pitch=layout.footprint.Footprint.RowPitch;
 TRY(src->Map(0,&empty,&ptr));
 for(UINT y=0;y<layout.rows;y++)for(UINT x=0;x<layout.bytesPerRow;x++)
  static_cast<BYTE*>(ptr)[y*pitch+x]=pattern(x,y);
 src->Unmap(0,nullptr);
 ComPtr<ID3D12CommandAllocator> alloc;ComPtr<ID3D12GraphicsCommandList> list;
 TRY(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&alloc)));
 TRY(dev->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,alloc.Get(),nullptr,IID_PPV_ARGS(&list)));
 D3D12_TEXTURE_COPY_LOCATION t{},s{};t.pResource=tex.Get();
 s.pResource=src.Get();s.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;s.PlacedFootprint=layout.footprint;
 list->CopyTextureRegion(&t,0,0,0,&s,nullptr);
 D3D12_RESOURCE_BARRIER b{};b.Transition.pResource=tex.Get();
 b.Transition.StateBefore=D3D12_RESOURCE_STATE_COPY_DEST;b.Transition.StateAfter=D3D12_RESOURCE_STATE_COPY_SOURCE;
 list->ResourceBarrier(1,&b);s.pResource=dst.Get();list->CopyTextureRegion(&s,0,0,0,&t,nullptr);
 TRY(list->Close());
 ComPtr<ID3D12Fence> fence;TRY(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));
 ID3D12CommandList* batch[]={list.Get()};queue->ExecuteCommandLists(1,batch);TRY(queue->Signal(fence.Get(),1));
 auto start=GetTickCount64();
 while(fence->GetCompletedValue()<1){if(GetTickCount64()-start>5000)throw std::string("Texture timeout");Sleep(1);}
 TRY(dev->GetDeviceRemovedReason());TRY(dst->Map(0,nullptr,&ptr));
 size_t errors=0;
 for(UINT y=0;y<layout.rows;y++)for(UINT x=0;x<layout.bytesPerRow;x++)
  errors+=static_cast<const BYTE*>(ptr)[y*pitch+x]!=pattern(x,y);
 dst->Unmap(0,&empty);
 if(errors)throw std::string("Falha na leitura de textura");
 log<<"PASS texture "<<w<<"x"<<h<<" DXGI "<<fmt<<" pitch "<<pitch<<" verified bytes "<<layout.rows*layout.bytesPerRow<<std::endl;
}
}
