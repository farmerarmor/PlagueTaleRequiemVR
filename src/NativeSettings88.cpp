#include "NativeSettings88.h"
#include "BootstrapProtocol88.h"
#include "Config88.h"
#include <windows.h>
#include <atomic>
namespace NativeSettings88 {namespace {uintptr_t base{};LogFn print{};Bootstrap88::Info* bootstrap{};std::atomic<bool> active{},restored{true};bool applied{};uint64_t mask{},original{};}
bool Initialize(uintptr_t b,LogFn p){base=b;print=p;auto h=GetModuleHandleW(L"RequiemVRBootstrap.dll");if(!h)h=GetModuleHandleW(L"RequiemVRBootstrap88.dll");if(!h)return false;bootstrap=reinterpret_cast<Bootstrap88::Info*>(GetProcAddress(h,"RequiemBootstrapInfo"));if(!bootstrap||bootstrap->magic!=Bootstrap88::Magic||bootstrap->version!=88||bootstrap->state!=3||bool(bootstrap->dlss)!=Config88::Get().dlss||bool(bootstrap->useHeadset)!=Config88::Get().headsetResolution)return false;if(print)print("STARTUP88 confirmed native target=%ux%u DLSS=%u preset=game; no live resizing",bootstrap->width,bootstrap->height,bootstrap->dlss);return true;}
void Active(bool on){active=on;if(on)restored=false;}
bool Restored(){return restored.load();}
bool DLSS(){return active.load()&&bootstrap&&bootstrap->dlss;}
bool ExpectedSize(unsigned& w,unsigned& h){if(!active.load()||!bootstrap||!bootstrap->useHeadset)return false;w=bootstrap->width;h=bootstrap->height;return w>=16&&h>=16;}
void Frame(void*){auto flags=reinterpret_cast<volatile LONG64*>(base+0x25bef90);if(active.load()){if(!applied){mask=Config88::Get().effectMask;original=uint64_t(InterlockedOr64(flags,LONG64(mask)))&mask;applied=true;if(print)print("EFFECTS88 forceOff=%llx originalBits=%llx",mask,original);}else InterlockedOr64(flags,LONG64(mask));}
 else{if(applied){auto before=InterlockedCompareExchange64(flags,0,0);for(;;){auto after=(before&~mask)|original;auto got=InterlockedCompareExchange64(flags,after,before);if(got==before)break;before=got;}applied=false;if(print)print("EFFECTS88 restored");}restored=true;}}
}
