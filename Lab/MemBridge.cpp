#define DF_MEMORY
#include "Bridge.h"
#include "Backend.h"
#include <mutex>
#include <vector>
#include <unordered_map>
#include <unordered_set>
// Windows host test profile: ordinary CPU heap, no graphics/physical heap attributes.
void* WINAPI XMemAllocDefault(SIZE_T n,UINT64 a){
 const unsigned shift=unsigned((a>>24)&31);
 if((a>>29)!=0 || (a&0xc000)!=0 || shift>16){SetLastError(ERROR_NOT_SUPPORTED);return nullptr;}
 return DfAlloc(n,SIZE_T(1)<<(shift<4?4:shift));
}
void* WINAPI XMemAlloc(SIZE_T n,UINT64 a){return XMemAllocDefault(n,a);}
void WINAPI XMemFreeDefault(void* p,UINT64){if(p&&!DfFree(p))SetLastError(ERROR_INVALID_ADDRESS);}
void WINAPI XMemFree(void* p,UINT64 a){XMemFreeDefault(p,a);}
BOOL WINAPI XMemIsToolsMemAvailable(){return FALSE;} // No separate tools memory on this host.
void* WINAPI XMemVirtualAlloc(void* p,SIZE_T n,DWORD flags,UINT64 a,DWORD protection){
 if(a||!n||(flags&~(MEM_COMMIT|MEM_RESERVE))||
    (protection!=PAGE_READWRITE&&protection!=PAGE_READONLY&&protection!=PAGE_NOACCESS)){
  SetLastError(ERROR_NOT_SUPPORTED);return nullptr;
 }
 return VirtualAlloc(p,n,flags,protection);
}
namespace {
 // A token points into a Windows section. It is not a physical address.
 struct Batch{HANDLE section;UINT64 count;SIZE_T refs;};
 std::unordered_map<UINT64,Batch> batches;
 std::unordered_map<void*,UINT64> mappings;
 std::mutex gate;
 constexpr UINT64 unit=65536,maxPages=8192;
 UINT64 live=0,serial=0;
 void* map(void* requested,UINT64 count,const UINT64* ids){
  if(!count||!ids||count>maxPages)return nullptr;
  UINT64 key=ids[0]>>32,first=ids[0]&0xffffffff;
  auto it=batches.find(key);
  if(it==batches.end()||first+count>it->second.count)return nullptr;
  for(UINT64 i=1;i<count;i++)if(ids[i]!=ids[0]+i)return nullptr;
  void* p=MapViewOfFileEx(it->second.section,FILE_MAP_WRITE,0,DWORD(first*unit),SIZE_T(count*unit),requested);
  if(!p)return nullptr;
  try{mappings.emplace(p,key);}catch(...){UnmapViewOfFile(p);return nullptr;}
  it->second.refs++;return p;
 }
 BOOL unmap(void* p){
  auto it=mappings.find(p);
  if(it==mappings.end()||!UnmapViewOfFile(p))return FALSE;
  batches.at(it->second).refs--;mappings.erase(it);return TRUE;
 }
}
BOOL WINAPI XMemAllocatePhysicalPages(UINT64 attrs,UINT64* count,UINT64* ids){
 if(!count||!ids||!*count||attrs||DfPageSize()!=unit)return FALSE;
 std::lock_guard<std::mutex> held(gate);
 UINT64 n=*count;
 if(n>maxPages-live||serial>=0xffffffff)return FALSE;
 HANDLE section=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(n*unit),nullptr);
 if(!section)return FALSE;
 UINT64 k=++serial;
 try{batches.emplace(k,Batch{section,n,0});}catch(...){CloseHandle(section);return FALSE;}
 for(UINT64 i=0;i<n;i++)ids[i]=(k<<32)|i;
 live+=n;return TRUE;
}
BOOL WINAPI XMemFreePhysicalPages(UINT64 count,const UINT64* ids){
 if(!ids||!count)return FALSE;
 std::lock_guard<std::mutex> held(gate);
 auto it=batches.find(ids[0]>>32);
 if(it==batches.end()||it->second.count!=count||it->second.refs)return FALSE;
 for(UINT64 i=0;i<count;i++)if(ids[i]!=((it->first<<32)|i))return FALSE;
 if(!CloseHandle(it->second.section))return FALSE;
 live-=count;batches.erase(it);return TRUE;
}
void* WINAPI XMemMapPhysicalPages(void* p,UINT64 count,const UINT64* ids){
 std::lock_guard<std::mutex> held(gate);return map(p,count,ids);
}
BOOL WINAPI DfUnmapWindow(void* p){
 std::lock_guard<std::mutex> held(gate);return unmap(p);
}
BOOL WINAPI XMemMapPhysicalPagesScatter(void* const* addresses,UINT32 n,const UINT64* ids){
 if(!addresses||!ids||!n||n>maxPages)return FALSE;
 std::lock_guard<std::mutex> held(gate);
 for(UINT32 i=0;i<n;i++){
  if(!addresses[i]||!map(addresses[i],1,ids+i)){
   while(i)unmap(addresses[--i]);return FALSE;
  }
 }
 return TRUE;
}
