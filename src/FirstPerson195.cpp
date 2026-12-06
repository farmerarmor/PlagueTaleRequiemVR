#include "FirstPerson195.h"
#include "FirstPersonGraph195.h"
#include "FirstPersonMath187.h"
#include "FirstPersonPosture195.h"
#include "OpenXR78.h"
#include "FirstPersonBody195.h"
#include <windows.h>
#include <atomic>
#include <cwchar>
#include <cstring>
namespace FirstPerson195 {namespace {
uintptr_t base{};wchar_t ini[32768]{};LogFn print{};SRWLOCK settingsLock=SRWLOCK_INIT;
struct Settings {bool enabled{};bool body=true,hideHead=true;float height=1.5f,forward=.18f,side{},crouchHeight=.95f,hugoHeight=1.03f,hugoCrouchHeight=.65f;} settings;
std::atomic<bool> allowed{},stopping{};bool key{},wasApplied{};uint64_t lastPoll{},anchors{},misses{};
uintptr_t lastPlayer{};FirstPersonPosture195::State posture;SRWLOCK postureLock=SRWLOCK_INIT;bool lastCrouch{};
#ifdef REQUIEM_FIRST_PERSON_TESTING
uint64_t testClock{};
#endif
uint64_t postureTime(){
#ifdef REQUIEM_FIRST_PERSON_TESTING
 if(testClock)return testClock;
#endif
 return GetTickCount64();
}
struct Reader {template<class T>T Read(uintptr_t p){return *reinterpret_cast<const T*>(p);}};
bool playerFor(void* cameraNode,const Tracking65::Matrix& native,FirstPersonGraph195::Player& player){
 __try{Reader r;return FirstPersonGraph195::PlayerFor(r,base,reinterpret_cast<uintptr_t>(cameraNode),native,player);}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
float number(const wchar_t* key,float fallback,float low,float high){
 wchar_t value[64],text[32];swprintf_s(text,L"%.6g",fallback);
 GetPrivateProfileStringW(L"Camera",key,text,value,_countof(value),ini);wchar_t* end{};
 auto f=wcstof(value,&end);return end!=value&&!*end&&std::isfinite(f)&&f>=low&&f<=high?f:fallback;
}
Settings snapshot(){AcquireSRWLockShared(&settingsLock);auto s=settings;ReleaseSRWLockShared(&settingsLock);return s;}
void poll(){
 auto now=GetTickCount64();if(now-lastPoll<200)return;lastPoll=now;
 Settings s;s.enabled=GetPrivateProfileIntW(L"Camera",L"FirstPerson",0,ini)!=0;
 s.body=GetPrivateProfileIntW(L"Camera",L"FirstPersonBody",1,ini)!=0;
 s.hideHead=GetPrivateProfileIntW(L"Camera",L"HideFirstPersonHead",1,ini)!=0;
 s.height=number(L"FirstPersonHeight",1.5f,.4f,2.2f);s.forward=number(L"FirstPersonForward",.18f,-.5f,.75f);
 s.crouchHeight=number(L"FirstPersonCrouchHeight",.95f,.4f,2.2f);
 s.hugoHeight=number(L"FirstPersonHugoHeight",1.03f,.4f,2.2f);
 s.hugoCrouchHeight=number(L"FirstPersonHugoCrouchHeight",.65f,.4f,2.2f);
 s.side=number(L"FirstPersonSide",0.f,-.5f,.5f);
 auto old=snapshot();AcquireSRWLockExclusive(&settingsLock);settings=s;ReleaseSRWLockExclusive(&settingsLock);
 if(print&&(old.body!=s.body||old.hideHead!=s.hideHead||old.enabled!=s.enabled||old.height!=s.height||old.forward!=s.forward||old.side!=s.side))
  print("CAM78 FP195 settings enabled=%d body=%d hideHead=%d height=%g forward=%g side=%g",s.enabled,s.body,s.hideHead,s.height,s.forward,s.side);
}
}
bool Initialize(uintptr_t game,const wchar_t* directory,LogFn log){
 base=game;print=log;swprintf_s(ini,L"%s\\RequiemVR.ini",directory);
 // The main runtime verifies SHA256 first; retain a separate native layout guard.
 const unsigned char cameraUpdate[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
 const unsigned char crouchGetter[]={0x0f,0xb6,0x81,0x20,0x34,0,0,0xc3};
 const unsigned char guiGetter[]={0x48,0x8b,0x05,0xc9,0xf8,0x3f,0x01,0xc3};
 if(memcmp(reinterpret_cast<const void*>(base+0xcf9ea0),cameraUpdate,sizeof(cameraUpdate))||
    memcmp(reinterpret_cast<const void*>(base+0x139cde0),guiGetter,sizeof(guiGetter))||
    memcmp(reinterpret_cast<const void*>(base+0x102b40),crouchGetter,sizeof(crouchGetter)))return false;
 #ifdef REQUIEM_FIRST_PERSON_TESTING
 FirstPersonBody195::TestSetup(base);
#else
 if(!FirstPersonBody195::Initialize(base,log))return false;
#endif
 poll();if(print)print("CAM78 FP195 ready; Insert toggles first/third person; native aim retained; unsupported camera falls back");return true;
}
void Frame(bool gameplay){
 allowed=gameplay&&!stopping.load();poll();
 const bool down=(GetAsyncKeyState(VK_INSERT)&0x8000)!=0;
 DWORD foreground{};GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
 if(down&&!key&&foreground==GetCurrentProcessId()&&!stopping.load()){
  auto s=snapshot();const wchar_t* name=L"FirstPerson";bool value;
  if(GetAsyncKeyState(VK_SHIFT)&0x8000){name=L"FirstPersonBody";value=s.body=!s.body;}
  else if(GetAsyncKeyState(VK_CONTROL)&0x8000){name=L"HideFirstPersonHead";value=s.hideHead=!s.hideHead;}
  else value=s.enabled=!s.enabled;
  if(WritePrivateProfileStringW(L"Camera",name,value?L"1":L"0",ini)){
   AcquireSRWLockExclusive(&settingsLock);settings=s;ReleaseSRWLockExclusive(&settingsLock);
   if(print)print("CAM78 FP195 Insert firstPerson=%d body=%d hideHead=%d saved=1",s.enabled,s.body,s.hideHead);
  }else if(print)print("CAM78 FP195 Insert could not save setting error=%lu",GetLastError());
 }
 key=down;
 auto s=snapshot();
 // The frame callback may see the last tracked matrix. Actor selection belongs
 // to ViewBase, after the native camera is restored, never to this callback.
 if(!s.enabled||!allowed.load()||!RequiemXR::ProjectionEnabled()){
  FirstPersonBody195::Apply(nullptr,s.body,s.hideHead);
  AcquireSRWLockExclusive(&postureLock);posture.Reset();ReleaseSRWLockExclusive(&postureLock);
 }
 FirstPersonBody195::Poll();
}
void Stop(){stopping=true;allowed=false;FirstPersonBody195::Stop();}
Tracking65::Matrix ViewBase(void* cameraNode,const Tracking65::Matrix& native){
 auto s=snapshot();FirstPersonGraph195::Player player{};Tracking65::Matrix view;
 bool applied=!stopping.load()&&allowed.load()&&s.enabled&&playerFor(cameraNode,native,player);
 float height=s.height;
 AcquireSRWLockExclusive(&postureLock);
 if(applied){bool hugo=player.character==FirstPersonGraph195::Character::Hugo;
  height=posture.Height(player.actor,player.crouched,hugo?s.hugoHeight:s.height,
    hugo?s.hugoCrouchHeight:s.crouchHeight,postureTime());
 }else posture.Reset();
 ReleaseSRWLockExclusive(&postureLock);
 if(applied)applied=FirstPersonMath187::Anchor(native,player.world,height,s.forward,s.side,view);
 FirstPersonBody195::Apply(applied?&player:nullptr,s.body,s.hideHead);
 if(applied)++anchors;else if(s.enabled&&allowed.load())++misses;
 if(applied!=wasApplied||(applied&&(player.actor!=lastPlayer||player.crouched!=lastCrouch))){
  if(print)print("CAM78 FP195 applied=%d player=%p node=%p anchors=%llu misses=%llu crouch=%d eyeHeight=%g native=(%g,%g,%g) view=(%g,%g,%g)",
   applied,reinterpret_cast<void*>(player.actor),reinterpret_cast<void*>(player.node),anchors,misses,player.crouched,height,
   native.m[12],native.m[13],native.m[14],applied?view.m[12]:native.m[12],applied?view.m[13]:native.m[13],applied?view.m[14]:native.m[14]);
  wasApplied=applied;lastPlayer=player.actor;lastCrouch=player.crouched;
 }
 return applied?view:native;
}
#ifdef REQUIEM_FIRST_PERSON_TESTING
void TestClock(uint64_t now){testClock=now;}
void TestSettings(bool enabled,bool gameplay,float height,float forward,float side){
 AcquireSRWLockExclusive(&settingsLock);settings={enabled,true,true,height,forward,side};ReleaseSRWLockExclusive(&settingsLock);allowed=gameplay;
}
#endif
}
