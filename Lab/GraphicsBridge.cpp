#define DF_GRAPHICS
#include "Bridge.h"
// The null profile requests a standard Windows device. Reject unverified Xbox parameters.
HRESULT WINAPI D3D12XboxCreateDevice(IUnknown* adapter,const void* profile,REFIID iid,void** out){
 if(!out)return E_POINTER;
 *out=nullptr;
 if(profile)return E_NOTIMPL;
 return D3D12CreateDevice(adapter,D3D_FEATURE_LEVEL_11_0,iid,out);
}
