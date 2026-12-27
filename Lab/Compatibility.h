#pragma once
#include "Backend.h"
#include <d3d12.h>
#include <windows.h>
#include <wrl/client.h>
#include <cstdint>
namespace df {
 // Internal Windows backend. No console entry points or guessed calling conventions.
 inline HRESULT serialize(const D3D12_ROOT_SIGNATURE_DESC& desc, ID3DBlob** result){
  D3D12_VERSIONED_ROOT_SIGNATURE_DESC versioned{};
  versioned.Version=D3D_ROOT_SIGNATURE_VERSION_1_0;
  versioned.Desc_1_0=desc;
  return DfSerialize(&versioned,result,nullptr);
 }
 class HostArena {
  size_t cap,used=0;
 public:
  explicit HostArena(size_t bytes):cap(bytes){}
  HostArena(const HostArena&)=delete;
  HostArena& operator=(const HostArena&)=delete;
  class Region {
   friend class HostArena;
   HostArena* owner=nullptr;
   void* ptr=nullptr;
   size_t bytes=0;
  public:
   Region()=default;
   Region(const Region&)=delete;
   Region& operator=(const Region&)=delete;
   ~Region(){release();}
   void* data() const{return ptr;}
   bool release(){
    if(!ptr)return true;
    if(!VirtualFree(ptr,0,MEM_RELEASE))return false;
    owner->used-=bytes;ptr=nullptr;bytes=0;owner=nullptr;return true;
   }
  };
  // One thread. The arena must outlive all its regions.
  bool allocate(Region& out,size_t size){
   SYSTEM_INFO si{};GetSystemInfo(&si);
   const size_t mask=si.dwPageSize-1;
   if(out.ptr||!size||size>SIZE_MAX-mask)return false;
   size=(size+mask)&~mask;
   if(size>cap-used)return false;
   void* p=VirtualAlloc(nullptr,size,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
   if(!p)return false;
   out.ptr=p;out.owner=this;out.bytes=size;used+=size;return true;
  }
  size_t committed()const{return used;}
 };
}
