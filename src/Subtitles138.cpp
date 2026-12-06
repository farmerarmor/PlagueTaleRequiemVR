#include "Subtitles138.h"
#include <windows.h>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstring>
namespace Subtitles138 { namespace {
uintptr_t game{};Setter setter{};LogFn print{};wchar_t ini[32768]{},folder[32768]{};
std::atomic<float> lift{.15f};std::atomic<bool> disabled{},restored{true};
bool f12Down{};uint64_t lastPoll{};void* previous{};float baseY{},lastY{},lastLift{};bool applied{},reportedActive{};
struct Panel {void* dialog{};void* object{};float position[4]{};float rect[8]{};};
template<class T>T read(const void* p,size_t offset=0){return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+offset);}
bool query(Panel& out){__try{
 auto gui=read<void*>(reinterpret_cast<void*>(game+0x279c6b0));if(!gui)return false;
 auto vt=read<uintptr_t>(gui);if(vt!=game+0x195f410&&vt!=game+0x1b98e98)return false;
 out.dialog=read<void*>(gui,0x1d88);if(!out.dialog||read<uintptr_t>(out.dialog)!=game+0x19be438)return false;
 out.object=read<void*>(out.dialog,0x5c0);if(!out.object||read<uintptr_t>(out.object)!=game+0x1bb9548||read<void*>(out.object,0x10)!=out.dialog)return false;
 out.position[0]=read<float>(out.object,0x1c8);out.position[1]=read<float>(out.object,0x1cc);
 out.position[2]=read<float>(out.object,0x1d8);out.position[3]=read<float>(out.object,0x1dc);
 memcpy(out.rect,static_cast<unsigned char*>(out.object)+0x30,sizeof(out.rect));
 for(auto v:out.position)if(!std::isfinite(v)||std::abs(v)>8.f)return false;
 return out.position[2]>0&&out.position[3]>0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}}

}
bool Initialize(uintptr_t base,const wchar_t* directory,LogFn log){game=base;print=log;wcscpy_s(folder,directory);swprintf_s(ini,L"%s\\RequiemVR.ini",directory);
 const unsigned char position[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0xf3,0x0f,0x10,0x12};
 const unsigned char dialog[]={0x48,0x89,0x8e,0x88,0x1d,0,0};const unsigned char panel[]={0x48,0x89,0x8f,0xc0,0x05,0,0};
 if(memcmp(reinterpret_cast<void*>(game+0x135ee70),position,sizeof(position))||memcmp(reinterpret_cast<void*>(game+0x9bbc44),dialog,sizeof(dialog))||memcmp(reinterpret_cast<void*>(game+0xaaf75a),panel,sizeof(panel)))return false;
 setter=reinterpret_cast<Setter>(game+0x135ee70);Poll();if(print)print("SUBTITLE138 exact native subtitle panel position setter ready; F12 toggles lift, UI SubtitleLift=%g",lift.load());return true;
}
void Frame(bool projectionActive){if(!setter)return;Panel p{};if(!query(p)){previous=nullptr;applied=false;restored=true;return;}
 const auto amount=disabled.load()?0.f:lift.load();const bool active=projectionActive&&amount>0;
 if(previous!=p.object){previous=p.object;baseY=p.position[1];lastY=baseY;applied=false;if(print)print("SUBTITLE138 panel=%p native position=(%g,%g,%g,%g)",p.object,p.position[0],p.position[1],p.position[2],p.position[3]);}
 // Adopt a new native anchor if the game changes its layout; never accumulate offsets.
 if(!applied||std::abs(p.position[1]-lastY)>0.00001f)baseY=p.position[1];
 auto wanted=active?baseY-amount:baseY;
 if(std::abs(wanted-p.position[1])>0.000001f){p.position[1]=wanted;setter(p.object,p.position);}
 lastY=wanted;applied=active;restored=!applied;
 if(reportedActive!=active||lastLift!=amount){reportedActive=active;lastLift=amount;if(print)print("SUBTITLE138 active=%d nativeY=%g displayedY=%g lift=%g width=%g height=%g",active,baseY,wanted,amount,p.position[2],p.position[3]);}
}
void Poll(){auto now=GetTickCount64();const bool down=(GetAsyncKeyState(VK_F12)&0x8000)!=0;if(down&&!f12Down){disabled=!disabled.load();if(print)print("SUBTITLE138 F12 lift enabled=%d",!disabled.load());}f12Down=down;
 if(now-lastPoll<200||!ini[0])return;lastPoll=now;wchar_t value[64];GetPrivateProfileStringW(L"UI",L"SubtitleLift",L"0.15",value,64,ini);wchar_t* end{};float v=wcstof(value,&end);if(!std::isfinite(v)||end==value||*end)v=.15f;v=std::clamp(v,0.f,.4f);if(v!=lift.load()){lift=v;if(print)print("SUBTITLE138 SubtitleLift=%g",v);}}
bool Restored(){return restored.load();}
#ifdef REQUIEM_SUBTITLE_TESTING
void InitializeTesting(uintptr_t base,Setter fn){game=base;setter=fn;previous=nullptr;applied=false;restored=true;lift=.15f;disabled=false;print=nullptr;ini[0]=0;}
void SettingsTesting(float v,bool off){lift=v;disabled=off;}
#endif
}
