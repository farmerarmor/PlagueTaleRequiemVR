#include "BootstrapProtocol88.h"
#include "DesktopPolicy83.h"
#include <intrin.h>
#include "MinHook.h"
#include <windows.h>
#include <bcrypt.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <algorithm>
extern "C" __declspec(dllexport) Bootstrap88::Info RequiemBootstrapInfo;
Bootstrap88::Info RequiemBootstrapInfo{};
namespace {
HMODULE self{};uintptr_t base{};HANDLE output=INVALID_HANDLE_VALUE;SRWLOCK logging=SRWLOCK_INIT;
using ResizeFn=void(*)(void*,const unsigned*);ResizeFn resizeOriginal{};
using VideoFn=void(*)(void*,const void*,bool);VideoFn videoOriginal{};
using AAFn=int(*)(void*);AAFn aaOriginal{};
void log(const char* f,...){char line[1024];int n=snprintf(line,sizeof(line),"%llu tid=%lu ",GetTickCount64(),GetCurrentThreadId());va_list a;va_start(a,f);vsnprintf_s(line+n,sizeof(line)-n,_TRUNCATE,f,a);va_end(a);strcat_s(line,"\n");AcquireSRWLockExclusive(&logging);if(output!=INVALID_HANDLE_VALUE){DWORD written;WriteFile(output,line,DWORD(strlen(line)),&written,nullptr);FlushFileBuffers(output);}ReleaseSRWLockExclusive(&logging);}
template<class T>T read(const void* p,size_t off,T fallback={}){__try{return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+off);}__except(EXCEPTION_EXECUTE_HANDLER){return fallback;}}
bool target(void* p){auto main=read<void*>(reinterpret_cast<void*>(base),0x23a5c10);return p==main||(!main&&read<unsigned>(p,0x140,~0u)==0);}
void resizeHook(void* window,const unsigned* native){unsigned size[2]={native[0],native[1]};const bool main=target(window);auto& info=RequiemBootstrapInfo;
 if(main&&info.useHeadset){size[0]=info.width;size[1]=info.height;auto lo=reinterpret_cast<float*>(base+0x22ee578),hi=lo+1;const float aspect=float(size[0])/size[1];*lo=std::min(*lo,aspect);*hi=std::max(*hi,aspect);}
 resizeOriginal(window,size);
 if(main){auto n=InterlockedIncrement64(reinterpret_cast<volatile LONG64*>(&info.calls));auto w=read<unsigned>(window,0x1dc),h=read<unsigned>(window,0x1e0);if(n<=4)log("BOOT88 native allocation size=%ux%u input=%ux%u calls=%llu",w,h,read<unsigned>(window,0x1cc),read<unsigned>(window,0x1d0),n);
  if(info.useHeadset&&(w!=info.width||h!=info.height)){InterlockedExchange(&info.state,6);log("BOOT88 requested startup size was clamped; VR must not attach");}else InterlockedExchange(&info.state,3);
 }
}
void videoHook(void* window,const void* parameters,bool allowClamp){
 alignas(16) unsigned char copy[0x30];memcpy(copy,parameters,sizeof(copy));auto dims=reinterpret_cast<unsigned*>(copy);
 const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress())-base;bool kept=false;
 if(target(window)&&RequiemBootstrapInfo.useHeadset){auto& info=RequiemBootstrapInfo;kept=DesktopPolicy83::Keep(dims[0],dims[1],info.width,info.height,read<unsigned>(window,0x150),read<unsigned>(window,0x154),caller==0xc10c61);
  static volatile LONG count{};auto n=InterlockedIncrement(&count);if(n<=12||kept)log("BOOT88 desktop request caller=%llx requested=%ux%u physical=%ux%u kept=%d",caller,read<unsigned>(parameters,0),read<unsigned>(parameters,4),dims[0],dims[1],kept);
 }
 videoOriginal(window,copy,allowClamp);
}
int aaHook(void*){return RequiemBootstrapInfo.dlss?8:0;}
bool hashMatches(){wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);if(f==INVALID_HANDLE_VALUE)return false;BCRYPT_ALG_HANDLE alg{};BCRYPT_HASH_HANDLE hash{};bool ok=false;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0&&BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0){unsigned char b[65536],digest[32];DWORD got{};bool valid=true;for(;;){if(!ReadFile(f,b,sizeof(b),&got,nullptr)){valid=false;break;}if(!got)break;if(BCryptHashData(hash,b,got,0)<0){valid=false;break;}}const unsigned char expected[]={0xb0,0x1c,0xfe,0xd8,0x34,0x8a,0x46,0xf8,0x3e,0xe1,0xb8,0x18,0xd6,0x86,0x01,0x4f,0xd3,0x69,0xa9,0x63,0x5f,0xd9,0x76,0x91,0xba,0x45,0x45,0xed,0x5d,0x79,0x8b,0x57};ok=valid&&BCryptFinishHash(hash,digest,32,0)>=0&&!memcmp(digest,expected,32);}
 if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(f);return ok;
}
bool late(){auto w=read<void*>(reinterpret_cast<void*>(base),0x23a5c10);if(!w)return false;for(auto off:{size_t(0x260),size_t(0x318),size_t(0x3d8)}){auto p=read<uintptr_t>(w,off);if(p>0x10000&&p<0x0000800000000000)return true;}return false;}
DWORD WINAPI worker(void*){auto& info=RequiemBootstrapInfo;info.pid=GetCurrentProcessId();InterlockedExchange(&info.state,1);wchar_t path[32768];GetModuleFileNameW(self,path,32768);auto slash=wcsrchr(path,L'\\');if(slash)wcscpy_s(slash,32768-(slash-path),L"\\RequiemVRBootstrap.log");output=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,0,nullptr);base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
 wchar_t name[96];swprintf_s(name,L"Local\\RequiemVR88-%lu",info.pid);HANDLE mapping=OpenFileMappingW(FILE_MAP_READ,FALSE,name);if(!mapping){log("BOOT88 startup parameters missing");InterlockedExchange(&info.state,6);return 1;}auto p=static_cast<const Bootstrap88::Parameters*>(MapViewOfFile(mapping,FILE_MAP_READ,0,0,sizeof(Bootstrap88::Parameters)));Bootstrap88::Parameters config;if(p){config=*p;UnmapViewOfFile(p);}CloseHandle(mapping);
 if(!p||config.magic!=Bootstrap88::Magic||config.version!=88||config.pid!=info.pid||config.dlss>1||config.useHeadset>1||(config.useHeadset&&(config.width<16||config.width>8192||config.height<16||config.height>8192))||!hashMatches()){log("BOOT88 invalid configuration or unsupported game; no hooks");InterlockedExchange(&info.state,6);return 2;}
 info.width=config.width;info.height=config.height;info.dlss=config.dlss;info.useHeadset=config.useHeadset;
 const unsigned char resize[]={0x40,0x53,0x48,0x83,0xec,0x20,0x8b,0x81,0x38,0x01,0,0},aa[]={0x8b,0x81,0x9c,0x02,0,0};
 if(late()||memcmp(reinterpret_cast<void*>(base+0xf69da0),resize,sizeof(resize))||memcmp(reinterpret_cast<void*>(base+0xebf5d0),aa,sizeof(aa))||memcmp(reinterpret_cast<void*>(base+0xf68f90),"\x40\x53\x48\x83\xec\x20\x0f\xb6\x42\x18",10)||memcmp(reinterpret_cast<void*>(base+0xc10c5c),"\xe8\x2f\x83\x35\x00",5)||MH_Initialize()!=MH_OK){log("BOOT88 target resources already exist or signatures invalid; startup refused");InterlockedExchange(&info.state,6);return 3;}
 bool hooks=MH_CreateHook(reinterpret_cast<void*>(base+0xf68f90),reinterpret_cast<void*>(videoHook),reinterpret_cast<void**>(&videoOriginal))==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(base+0xf69da0),reinterpret_cast<void*>(resizeHook),reinterpret_cast<void**>(&resizeOriginal))==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(base+0xebf5d0),reinterpret_cast<void*>(aaHook),reinterpret_cast<void**>(&aaOriginal))==MH_OK;
 if(!hooks||late()||MH_EnableHook(MH_ALL_HOOKS)!=MH_OK){MH_Uninitialize();log("BOOT88 early hook activation refused");InterlockedExchange(&info.state,6);return 4;}
 InterlockedCompareExchange(&info.state,2,1);log("BOOT88 early native settings ready target=%ux%u DLSS=%u preset=game; no GPU/VR hooks",info.width,info.height,info.dlss);return 0;
}
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH){self=h;DisableThreadLibraryCalls(h);auto t=CreateThread(nullptr,0,worker,nullptr,0,nullptr);if(t)CloseHandle(t);}return TRUE;}
