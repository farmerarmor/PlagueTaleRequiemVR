#pragma once
#include <atomic>
#include <cstdint>
namespace Streamline15Bridge78 {
// The host's Streamline1.5 ABI. Do not substitute the Streamline2.x API.
using TagFn=bool(*)(const void*,unsigned,unsigned,void*);
using ConstantsFn=bool(*)(const void*,unsigned,unsigned);
using OptionsFn=bool(*)(unsigned,const void*,unsigned,unsigned);
using EvaluateFn=bool(*)(void*,unsigned,unsigned,unsigned);
inline thread_local int eye=-1;
struct EyeScope {int before;explicit EyeScope(int e):before(eye){eye=e;}~EyeScope(){eye=before;}};
inline unsigned viewport(unsigned id){return eye<0?id:(id&~1u)|unsigned(eye);}
struct Counts {std::atomic<uint64_t> tags{},constants{},options{},evaluations{},failures{};};
struct Api {
 TagFn tag{};ConstantsFn constants{};OptionsFn options{};EvaluateFn evaluate{};
 Counts counts[2];
 bool Tag(const void* resource,unsigned type,unsigned id,void* commands){bool ok=tag(resource,type,viewport(id),commands);if(eye>=0){++counts[eye].tags;if(!ok)++counts[eye].failures;}return ok;}
 bool Constants(const void* value,unsigned frame,unsigned id){bool ok=constants(value,frame,viewport(id));if(eye>=0){++counts[eye].constants;if(!ok)++counts[eye].failures;}return ok;}
 bool Options(unsigned feature,const void* value,unsigned frame,unsigned id){bool ok=options(feature,value,frame,feature==0?viewport(id):id);if(eye>=0&&feature==0){++counts[eye].options;if(!ok)++counts[eye].failures;}return ok;}
 bool Evaluate(void* commands,unsigned feature,unsigned frame,unsigned id){bool ok=evaluate(commands,feature,frame,feature==0?viewport(id):id);if(eye>=0&&feature==0){++counts[eye].evaluations;if(!ok)++counts[eye].failures;}return ok;}
};
inline void InvalidateFrameCache(void* entry){auto b=static_cast<unsigned char*>(entry);*reinterpret_cast<unsigned*>(b+0x1b8)=0;*reinterpret_cast<unsigned*>(b+0x1bc)=0;}
}
