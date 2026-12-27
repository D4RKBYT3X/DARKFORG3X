#pragma once
#include <windows.h>
#include <d3d12.h>
#ifdef DF_BUILD
#define DFAPI extern "C" __declspec(dllexport)
#else
#define DFAPI extern "C" __declspec(dllimport)
#endif
// Windows backend interface, not a console ABI.
struct DfStats { SIZE_T blocks,requested,committed,peak,workingSet; };
DFAPI void* WINAPI DfAlloc(SIZE_T bytes,SIZE_T alignment);
DFAPI void* WINAPI DfAllocDefault(SIZE_T bytes);
DFAPI void* WINAPI DfVirtualAlloc(SIZE_T bytes);
DFAPI BOOL WINAPI DfFree(void* p);
DFAPI BOOL WINAPI DfFreeDefault(void* p);
DFAPI BOOL WINAPI DfTransfer(void* dst,SIZE_T dstOffset,const void* src,SIZE_T srcOffset,SIZE_T bytes);
DFAPI BOOL WINAPI DfGetStats(DfStats* out);
DFAPI HRESULT WINAPI DfSerialize(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* desc,ID3DBlob** blob,ID3DBlob** errors);
// Process-local, pageable Windows sections. No hardware page addresses are exposed.
DFAPI SIZE_T WINAPI DfPageSize();
DFAPI UINT64 WINAPI DfCreatePages(SIZE_T count);
DFAPI BOOL WINAPI DfReleasePages(UINT64 id);
DFAPI void* WINAPI DfMapPages(UINT64 id,SIZE_T first,SIZE_T count);
DFAPI BOOL WINAPI DfMapScatter(UINT64 id,const SIZE_T* indices,SIZE_T count,void** views);
DFAPI BOOL WINAPI DfUnmap(void* view);
DFAPI SIZE_T WINAPI DfVirtualQuery(const void* address,MEMORY_BASIC_INFORMATION* result,SIZE_T size);
