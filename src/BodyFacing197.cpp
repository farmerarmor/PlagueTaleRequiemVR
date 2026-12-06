#include "BodyFacing197.h"
#include "TrackedCamera197.h"
#include <windows.h>
#include <intrin.h>
#include <MinHook.h>
#include <atomic>
#include <cstring>
namespace BodyFacing197 {namespace {
using Matrix=Tracking65::Matrix;using WorldFn=Matrix*(*)(void*);
uintptr_t base{};WorldFn original{};LogFn print{};wchar_t ini[32768]{};
std::atomic<bool> followHead{},stopping{};
std::atomic<uint64_t> reads{},redirects{},fallbacks{};
bool key{};uint64_t lastPoll{},nextLog{};
Matrix* characterWorld(void* viewport){
 const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
 auto actual=original(viewport);
 // The native getter is shared with rendering, visibility and UI. The only
 // redirected return address is the verified character input-to-world converter.
 if(caller!=base+0x850f92)return actual;
 ++reads;if(stopping.load()||followHead.load())return actual;
 alignas(16) static thread_local Matrix heading;
 if(TrackedCamera::CharacterHeading(viewport,actual,heading)){++redirects;return &heading;}
 ++fallbacks;return actual;
}
}
bool Initialize(uintptr_t game,const wchar_t* directory,LogFn log){
 base=game;print=log;swprintf_s(ini,L"%s\\RequiemVR.ini",directory);
 const unsigned char getter[]={0x48,0x8b,0x51,0x68,0x48,0x85,0xd2,0x75,0x10};
 const unsigned char consumer[]={0x48,0x8b,0x0c,0xd1,0xe8,0xfe,0xfd,0x4a,0};
 if(memcmp(reinterpret_cast<void*>(base+0xd00d90),getter,sizeof(getter))||
    memcmp(reinterpret_cast<void*>(base+0x850f89),consumer,sizeof(consumer)))return false;
 followHead=GetPrivateProfileIntW(L"Camera",L"BodyFollowsHead",0,ini)!=0;
 auto status=MH_CreateHook(reinterpret_cast<void*>(base+0xd00d90),reinterpret_cast<void*>(characterWorld),reinterpret_cast<void**>(&original));
 if(print)print("CAM78 FACING197 native character caller850f92 hook=%d BodyFollowsHead=%d; canonical tracked visibility camera retained",int(status),followHead.load());
 return status==MH_OK;
}
void Frame(){
 auto now=GetTickCount64();if(now-lastPoll>=200){lastPoll=now;bool value=GetPrivateProfileIntW(L"Camera",L"BodyFollowsHead",0,ini)!=0;
  if(value!=followHead.exchange(value)&&print)print("CAM78 FACING197 BodyFollowsHead=%d",value);}
 const bool down=(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(GetAsyncKeyState(VK_HOME)&0x8000);
 DWORD foreground{};GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
 if(down&&!key&&foreground==GetCurrentProcessId()&&!stopping.load()){
  bool value=!followHead.load();if(WritePrivateProfileStringW(L"Camera",L"BodyFollowsHead",value?L"1":L"0",ini)){
   followHead=value;if(print)print("CAM78 FACING197 Ctrl+Home BodyFollowsHead=%d",value);}
 }
 key=down;
 if(print&&now>=nextLog){nextLog=now+10000;print("CAM78 FACING197 BodyFollowsHead=%d characterReads=%llu originalHeading=%llu fallback=%llu",followHead.load(),reads.load(),redirects.load(),fallbacks.load());}
}
void Stop(){stopping=true;}
}
