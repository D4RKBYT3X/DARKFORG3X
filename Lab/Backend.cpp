#define DF_BUILD
#include "Backend.h"
#include <psapi.h>
#include <unordered_map>
#include <mutex>
#include <cstdlib>
#include <cstring>
namespace {
 struct Block {SIZE_T bytes,charge;bool pages;};
 std::mutex lock;
 std::unordered_map<const void*,Block> blocks;
 DfStats stats{};
 void* allocate(SIZE_T n,SIZE_T alignment,bool pages){
  if(!n || alignment<sizeof(void*) || alignment>65536 || (alignment&(alignment-1)))return nullptr;
  SYSTEM_INFO sys{};GetSystemInfo(&sys);
  const SIZE_T mask=sys.dwPageSize-1;
  if(n>SIZE_MAX-mask-alignment)return nullptr;
  std::lock_guard<std::mutex> guard(lock);
  if(stats.requested>SIZE_MAX-n)return nullptr;
  void* p=pages?VirtualAlloc(nullptr,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE):_aligned_malloc(n,alignment);
  if(!p)return nullptr;
  SIZE_T charge=pages?((n+mask)&~mask):0;
  try{blocks.emplace(p,Block{n,charge,pages});}
  catch(...){if(pages)VirtualFree(p,0,MEM_RELEASE);else _aligned_free(p);return nullptr;}
  ++stats.blocks;stats.requested+=n;stats.committed+=charge;
  if(stats.requested>stats.peak)stats.peak=stats.requested;
  return p;
 }
}
void* WINAPI DfAlloc(SIZE_T n,SIZE_T a){return allocate(n,a,false);}
void* WINAPI DfAllocDefault(SIZE_T n){return DfAlloc(n,16);}
void* WINAPI DfVirtualAlloc(SIZE_T n){return allocate(n,16,true);}
BOOL WINAPI DfFree(void* p){
 std::lock_guard<std::mutex> guard(lock);
 auto it=blocks.find(p);if(it==blocks.end())return FALSE;
 if(it->second.pages){if(!VirtualFree(p,0,MEM_RELEASE))return FALSE;}
 else _aligned_free(p);
 stats.requested-=it->second.bytes;stats.committed-=it->second.charge;
 --stats.blocks;blocks.erase(it);return TRUE;
}
BOOL WINAPI DfFreeDefault(void* p){return DfFree(p);}
BOOL WINAPI DfTransfer(void* dst,SIZE_T a,const void* src,SIZE_T b,SIZE_T n){
 std::lock_guard<std::mutex> guard(lock);
 auto d=blocks.find(dst),s=blocks.find(src);
 if(d==blocks.end()||s==blocks.end()||a>d->second.bytes||b>s->second.bytes||
    n>d->second.bytes-a||n>s->second.bytes-b)return FALSE;
 memmove(static_cast<char*>(dst)+a,static_cast<const char*>(src)+b,n);return TRUE;
}
BOOL WINAPI DfGetStats(DfStats* out){
 if(!out)return FALSE;
 PROCESS_MEMORY_COUNTERS counters{};
 if(!GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters)))return FALSE;
 std::lock_guard<std::mutex> guard(lock);
 *out=stats;out->workingSet=counters.WorkingSetSize;return TRUE;
}
HRESULT WINAPI DfSerialize(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* desc,ID3DBlob** blob,ID3DBlob** errors){
 if(!desc||!blob)return E_INVALIDARG;
 return D3D12SerializeVersionedRootSignature(desc,blob,errors);
}
#include <vector>
namespace {
 struct Pages {HANDLE section;SIZE_T count;SIZE_T refs;};
 std::unordered_map<UINT64,Pages> groups;
 std::unordered_map<void*,UINT64> views;
 std::mutex pageLock;
 UINT64 serial=0;
 SIZE_T pageBytes=0;
 constexpr SIZE_T pageLimit=512ull*1024*1024;
 void* mapRange(UINT64 id,SIZE_T first,SIZE_T count){
  auto it=groups.find(id);
  if(it==groups.end()||!count||first>=it->second.count||count>it->second.count-first)return nullptr;
  auto unit=DfPageSize();
  auto p=MapViewOfFile(it->second.section,FILE_MAP_WRITE,0,DWORD(first*unit),count*unit);
  if(!p)return nullptr;
  try{views.emplace(p,id);}catch(...){UnmapViewOfFile(p);return nullptr;}
  ++it->second.refs;return p;
 }
 BOOL drop(void* ptr){
  auto it=views.find(ptr);
  if(it==views.end()||!UnmapViewOfFile(ptr))return FALSE;
  --groups.find(it->second)->second.refs;views.erase(it);return TRUE;
 }
}
SIZE_T WINAPI DfPageSize(){
 SYSTEM_INFO info{};GetSystemInfo(&info);return info.dwAllocationGranularity;
}
UINT64 WINAPI DfCreatePages(SIZE_T count){
 std::lock_guard<std::mutex> guard(pageLock);
 const auto unit=DfPageSize();
 if(!count||count>(pageLimit-pageBytes)/unit||serial==UINT64_MAX)return 0;
 HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(count*unit),nullptr);
 if(!h)return 0;
 try{groups.emplace(++serial,Pages{h,count,0});}catch(...){CloseHandle(h);return 0;}
 pageBytes+=count*unit;return serial;
}
BOOL WINAPI DfReleasePages(UINT64 id){
 std::lock_guard<std::mutex> guard(pageLock);
 auto it=groups.find(id);
 if(it==groups.end()||it->second.refs||!CloseHandle(it->second.section))return FALSE;
 pageBytes-=it->second.count*DfPageSize();groups.erase(it);return TRUE;
}
void* WINAPI DfMapPages(UINT64 id,SIZE_T first,SIZE_T count){
 std::lock_guard<std::mutex> guard(pageLock);return mapRange(id,first,count);
}
BOOL WINAPI DfMapScatter(UINT64 id,const SIZE_T* indices,SIZE_T count,void** out){
 if(!indices||!out||!count||count>4096)return FALSE;
 std::lock_guard<std::mutex> guard(pageLock);
 std::vector<void*> tmp;
 try{tmp.resize(count);}catch(...){return FALSE;}
 for(SIZE_T n=0;n<count;n++){
  tmp[n]=mapRange(id,indices[n],1);
  if(!tmp[n]){while(n)drop(tmp[--n]);return FALSE;}
 }
 memcpy(out,tmp.data(),count*sizeof(void*));return TRUE;
}
BOOL WINAPI DfUnmap(void* p){std::lock_guard<std::mutex> guard(pageLock);return drop(p);}
SIZE_T WINAPI DfVirtualQuery(const void* address,MEMORY_BASIC_INFORMATION* result,SIZE_T size){
 if(!result||size<sizeof(*result)){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
 return VirtualQuery(address,result,size);
}
