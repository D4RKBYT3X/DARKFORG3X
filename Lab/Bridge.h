#pragma once
#include <windows.h>
#include <d3d12.h>
#ifdef DF_MEMORY
#define XM extern "C" __declspec(dllexport)
#else
#define XM extern "C" __declspec(dllimport)
#endif
XM void* WINAPI XMemAlloc(SIZE_T,UINT64);
XM void* WINAPI XMemAllocDefault(SIZE_T,UINT64);
XM void WINAPI XMemFree(void*,UINT64);
XM void WINAPI XMemFreeDefault(void*,UINT64);
XM BOOL WINAPI XMemIsToolsMemAvailable();
XM void* WINAPI XMemVirtualAlloc(void*,SIZE_T,DWORD,UINT64,DWORD);
XM BOOL WINAPI XMemAllocatePhysicalPages(UINT64,UINT64*,UINT64*);
XM BOOL WINAPI XMemFreePhysicalPages(UINT64,const UINT64*);
XM void* WINAPI XMemMapPhysicalPages(void*,UINT64,const UINT64*);
XM BOOL WINAPI XMemMapPhysicalPagesScatter(void* const*,UINT32,const UINT64*);
XM BOOL WINAPI DfUnmapWindow(void*);
#ifdef DF_GRAPHICS
#define XS extern "C" __declspec(dllexport)
#else
#define XS extern "C" __declspec(dllimport)
#endif
XS HRESULT WINAPI D3D12XboxCreateDevice(IUnknown*,const void*,REFIID,void**);
