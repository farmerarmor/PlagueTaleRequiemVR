#include "NativeDLSS78.h"
#include <windows.h>
#include <d3d12.h>
#include <cstring>
namespace NativeDLSS78 {namespace {
using namespace Streamline15Bridge78;
uintptr_t base{};LogFn print{};Api api;bool installed{};
constexpr uintptr_t offsets[]={0x23a6270,0x23a6278,0x23a6280,0x23a6290};void* originals[4]{};
bool tag(const void* resource,unsigned type,unsigned id,void* cmd){
 if(eye>=0&&api.counts[eye].tags.load()<6&&resource&&print){auto raw=*reinterpret_cast<ID3D12Resource* const*>(static_cast<const unsigned char*>(resource)+8);if(raw){auto d=raw->GetDesc();print("DLSS tag eye=%d viewport=%u type=%u native=%p size=%llux%u array=%u format=%u",eye,viewport(id),type,raw,d.Width,d.Height,d.DepthOrArraySize,d.Format);}}
 return api.Tag(resource,type,id,cmd);
}
bool constants(const void* values,unsigned frame,unsigned id){bool ok=api.Constants(values,frame,id);if(eye>=0&&api.counts[eye].constants.load()<=2&&print)print("DLSS constants eye=%d viewport=%u frame=%u ok=%d",eye,viewport(id),frame,ok);return ok;}
bool options(unsigned feature,const void* values,unsigned frame,unsigned id){bool ok=api.Options(feature,values,frame,id);if(eye>=0&&feature==0&&api.counts[eye].options.load()<=2&&print)print("DLSS options eye=%d viewport=%u frame=%u ok=%d",eye,viewport(id),frame,ok);return ok;}
bool evaluate(void* cmd,unsigned feature,unsigned frame,unsigned id){bool ok=api.Evaluate(cmd,feature,frame,id);if(eye>=0&&feature==0&&api.counts[eye].evaluations.load()<=2&&print)print("DLSS evaluate eye=%d viewport=%u frame=%u ok=%d",eye,viewport(id),frame,ok);return ok;}
void* callbacks[]={reinterpret_cast<void*>(tag),reinterpret_cast<void*>(constants),reinterpret_cast<void*>(options),reinterpret_cast<void*>(evaluate)};
template<class T>T read(const void* p,size_t n,T fallback={}){__try{return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+n);}__except(EXCEPTION_EXECUTE_HANDLER){return fallback;}}
}
bool Initialize(uintptr_t image,LogFn log){base=image;print=log;const char* names[]={"slSetTag","slSetConstants","slSetFeatureConstants","slEvaluateFeature"};auto module=GetModuleHandleW(L"sl.interposer.dll");if(!module){if(print)print("DLSS Streamline interposer is not loaded; clean launch without -nosl required");return false;}
 for(unsigned i=0;i<4;++i){originals[i]=read<void*>(reinterpret_cast<void*>(image),offsets[i]);if(!originals[i]||originals[i]!=reinterpret_cast<void*>(GetProcAddress(module,names[i])))return false;}
 api.tag=reinterpret_cast<TagFn>(originals[0]);api.constants=reinterpret_cast<ConstantsFn>(originals[1]);api.options=reinterpret_cast<OptionsFn>(originals[2]);api.evaluate=reinterpret_cast<EvaluateFn>(originals[3]);return true;
}
bool Activate(){for(unsigned i=0;i<4;++i){auto slot=reinterpret_cast<void* volatile*>(base+offsets[i]);if(InterlockedCompareExchangePointer(slot,callbacks[i],originals[i])!=originals[i]){for(unsigned j=0;j<i;++j)InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(base+offsets[j]),originals[j],callbacks[j]);return false;}}installed=true;return true;}
void Restore(){if(!installed)return;for(unsigned i=0;i<4;++i)InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(base+offsets[i]),originals[i],callbacks[i]);installed=false;}
bool Prepare(void* state,void* data,void* context,PrepareFn original){
 if(Streamline15Bridge78::eye>=0){
  const auto packet=read<void*>(data,0x6f8);const auto slot=read<unsigned>(data,0x3ac)*2+read<unsigned>(packet,0x2cc);
  // The native cache sees one shared texture index. Both logical DLSS eyes must
  // receive the constants/options for this same game frame, even on eye1.
  using LockFn=void(*)(void*);auto lock=reinterpret_cast<LockFn>(base+0xb25bd0),unlock=reinterpret_cast<LockFn>(base+0xb25be0);auto mutex=static_cast<unsigned char*>(state)+0x20;
  lock(mutex);const auto count=read<unsigned>(state,0x54);auto entries=read<unsigned char*>(state,0x58);
  if(entries&&count<4096&&slot<count)Streamline15Bridge78::InvalidateFrameCache(entries+slot*0x1c8);
  unlock(mutex);
 }
 return original(state,data,context);
}
void Summary(){for(unsigned e=0;e<2;++e){auto& c=api.counts[e];if(print)print("DLSS eye=%u tags=%llu constants=%llu options=%llu evaluations=%llu failures=%llu",e,c.tags.load(),c.constants.load(),c.options.load(),c.evaluations.load(),c.failures.load());}}
}
