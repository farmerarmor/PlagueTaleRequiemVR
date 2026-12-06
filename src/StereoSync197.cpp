#include "StereoSync62.h"
#include <windows.h>
#include <wrl/client.h>
#include <array>
#include <algorithm>
using Microsoft::WRL::ComPtr;
namespace StereoSync {namespace {
constexpr unsigned MaxGates=48,MaxEpochs=64,MaxTags=512,MaxQueues=8,MaxPending=48;
SRWLOCK mutex=SRWLOCK_INIT;ComPtr<ID3D12Device> device;LogFn print{};bool healthy=true;
struct Guard {Guard(){AcquireSRWLockExclusive(&mutex);}~Guard(){ReleaseSRWLockExclusive(&mutex);}};
struct Epoch {uint64_t serial{},frame{},value{},mask{},born{};bool sealed{},ended{},taggedLeft{};};std::array<Epoch,MaxEpochs> epochs{};
struct Gate {ComPtr<ID3D12Fence> native,right;};std::array<Gate,MaxGates> gates{};unsigned gateCount{};
struct Sample {ComPtr<ID3D12Fence> fence;UINT64 value{};};std::array<Sample,256> samples{};unsigned sampleCount{};
struct TagInfo {ID3D12CommandList* list{};uint64_t serial{};int eye{-1};};std::array<TagInfo,MaxTags> tags{};
struct Pending {ComPtr<ID3D12Fence> fence;UINT64 value{};FenceFn original{};};
struct QueueInfo {ID3D12CommandQueue* queue{};uint64_t serial{};int eye{-1};std::array<Pending,MaxPending> pending{};unsigned count{};};std::array<QueueInfo,MaxQueues> queues{};
thread_local uint64_t recordingSerial{};thread_local int recordingEye{-1};Stats stats{};uint64_t nextSerial{},nativeOnlyFrames{};
Epoch* epoch(uint64_t serial){if(!serial)return nullptr;for(auto& e:epochs)if(e.serial==serial)return &e;return nullptr;}
Epoch* epochValue(ID3D12Fence* fence,UINT64 value){
 if(!value)return nullptr;
 for(auto& e:epochs)if(e.serial&&e.sealed&&e.value==value)
  for(unsigned i=0;i<gateCount;++i)
   if((e.mask&(1ull<<i))&&gates[i].native.Get()==fence)return &e;
 return nullptr;
}
QueueInfo* queueInfo(ID3D12CommandQueue* q){for(auto& i:queues)if(i.queue==q)return &i;for(auto& i:queues)if(!i.queue){i.queue=q;return &i;}return nullptr;}
ID3D12Fence* replacement(ID3D12Fence* f,UINT64 v){auto e=epochValue(f,v);if(!e)return nullptr;for(unsigned i=0;i<gateCount;++i)if((e->mask&(1ull<<i))&&gates[i].native.Get()==f)return gates[i].right.Get();return nullptr;}
bool reached(const Epoch& e){if(!e.sealed)return e.ended;for(unsigned i=0;i<gateCount;++i)if(e.mask&(1ull<<i)){auto v=gates[i].right->GetCompletedValue();if(v==UINT64_MAX||v<e.serial)return false;}return true;}
void flush(QueueInfo& q,uint64_t serial,int eye){for(unsigned i=0;i<q.count;++i){auto& p=q.pending[i];auto e=epoch(serial);auto r=eye==1&&e&&e->value==p.value?replacement(p.fence.Get(),p.value):nullptr;const auto hr=p.original(q.queue,r?r:p.fence.Get(),r?e->serial:p.value);if(r)++stats.rightWaits;if(FAILED(hr)){healthy=false;++stats.failures;}p.fence.Reset();}q.count=0;}
void abortLocked(const char* reason){if(!healthy)return;healthy=false;++stats.failures;
 // Release only fences owned by this bridge. Native dependency/completion values are never CPU-advanced.
 for(unsigned i=0;i<gateCount;++i)gates[i].right->Signal(nextSerial);
 for(auto& q:queues)if(q.queue&&q.count)flush(q,0,-1);
 if(print)print("snapshot SYNC62 aborted reason=%s privateValue=%llu gates=%u",reason,nextSerial,gateCount);
}
void retire(){for(auto& e:epochs)if(e.serial&&e.ended&&e.serial!=recordingSerial&&reached(e)){const auto serial=e.serial;for(auto& t:tags)if(t.serial==serial)t={};e={};++stats.retired;}}
void sample(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v){auto e=epoch(recordingSerial);if(!healthy||!e||e->sealed||recordingEye!=0||!v||q->GetDesc().Type!=D3D12_COMMAND_LIST_TYPE_DIRECT)return;for(unsigned i=0;i<sampleCount;++i)if(samples[i].fence.Get()==f&&samples[i].value==v)return;
 if(sampleCount==samples.size()){abortLocked("left dependency sample capacity");return;}samples[sampleCount].fence=f;samples[sampleCount++].value=v;
}
bool seal(){auto e=epoch(recordingSerial);if(!healthy||!e)return false;if(e->sealed)return true;
 // Menu/loading frames can have no scene compute dependencies.
 if(!sampleCount)return true;
 unsigned best=0;UINT64 value=0;
 for(unsigned i=0;i<sampleCount;++i){unsigned count=0;for(unsigned j=0;j<sampleCount;++j)if(samples[j].value==samples[i].value)++count;if(count>best){best=count;value=samples[i].value;}}
 if(best<2){
  // Menus/loading may submit independent native progress fences whose counters
  // have no shared scene value. They are not a stereo compute dependency set.
  // This is allowed ONLY when no per-eye compute recording was observed in the
  // left pass. The sticky epoch bit survives command-list Reset/reuse.
  if(e->taggedLeft){abortLocked("tagged scene has incomplete dependency set");return false;}
  ++nativeOnlyFrames;
  if(print&&nativeOnlyFrames<=4)print("snapshot SYNC197 native-only transition frame=%llu samples=%u; no per-eye compute; native fences retained",e->frame,sampleCount);
  for(unsigned i=0;i<sampleCount;++i)samples[i].fence.Reset();sampleCount=0;return true;
 }
 if(best>MaxGates){abortLocked("scene dependency gate capacity");return false;}
 uint64_t mask=0;for(unsigned i=0;i<sampleCount;++i){auto& s=samples[i];if(s.value!=value)continue;
  if(epochValue(s.fence.Get(),value)){abortLocked("native dependency value reused while its previous pair is pending");return false;}
  unsigned index=0;for(;index<gateCount;++index)if(gates[index].native.Get()==s.fence.Get())break;
  if(index==gateCount){
   // Scene loading may replace native fences. Reuse a gate only after its pairs retire.
   for(unsigned candidate=0;candidate<gateCount;++candidate){
    bool used=false;
    for(const auto& pending:epochs)if(pending.serial&&(pending.mask&(1ull<<candidate)))used=true;
    for(unsigned n=0;n<sampleCount;++n)if(samples[n].fence.Get()==gates[candidate].native.Get())used=true;
    if(!(mask&(1ull<<candidate))&&!used){index=candidate;break;}
   }
   if(index==gateCount){
    if(gateCount==MaxGates){abortLocked("gate capacity");return false;}
    if(FAILED(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&gates[index].right)))){abortLocked("private fence creation");return false;}
    ++gateCount;
   }
   gates[index].native=s.fence;
  }
  mask|=1ull<<index;
 }
 e->value=value;e->mask=mask;e->sealed=true;++stats.sealed;
 if(print&&(stats.sealed<=2||stats.sealed%60==0))print("SYNC62 sealed pair=%llu serial=%llu nativeValue=%llu gates=%u retired=%llu",stats.pairs,e->serial,value,gateCount,stats.retired);
 for(unsigned i=0;i<sampleCount;++i)samples[i].fence.Reset();sampleCount=0;return true;
}
}
bool Initialize(ID3D12Device* d,LogFn log){Guard guard;if(device)return false;device=d;print=log;healthy=bool(device);return healthy;}
bool Begin(uint64_t frame){Guard guard;if(!healthy||recordingSerial)return false;retire();Epoch* free=nullptr;for(auto& e:epochs)if(!e.serial){free=&e;break;}if(!free){abortLocked("unretired epoch capacity");return false;}
 *free={++nextSerial,frame,0,0,GetTickCount64(),false,false};recordingSerial=free->serial;recordingEye=-1;sampleCount=0;++stats.pairs;return true;
}
void SetEye(int eye){Guard guard;if(eye==1&&recordingEye!=1)seal();recordingEye=eye;}
void End(){Guard guard;if(auto e=epoch(recordingSerial))e->ended=true;recordingSerial=0;recordingEye=-1;}
void Tag(ID3D12CommandList* list){if(!list)return;Guard guard;if(!healthy||!recordingSerial||recordingEye<0||recordingEye>1)return;if(recordingEye==0)if(auto e=epoch(recordingSerial))e->taggedLeft=true;TagInfo* free=nullptr;for(auto& t:tags){if(t.list==list){if(t.serial==recordingSerial&&t.eye!=recordingEye){abortLocked("command list reused across eyes without Reset");return;}t={list,recordingSerial,recordingEye};return;}if(!t.list&&!free)free=&t;}if(!free){abortLocked("command list tag capacity");return;}*free={list,recordingSerial,recordingEye};}
void Reset(ID3D12CommandList* list){Guard guard;for(auto& t:tags)if(t.list==list){t={};return;}}
HRESULT Wait(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v,FenceFn original){Guard guard;sample(q,f,v);auto r=healthy?replacement(f,v):nullptr;
 if(r){const auto type=q->GetDesc().Type;if(type==D3D12_COMMAND_LIST_TYPE_COMPUTE){auto info=queueInfo(q);if(!info||info->count==MaxPending){abortLocked("pending compute wait capacity");return original(q,f,v);}auto& p=info->pending[info->count++];p.fence=f;p.value=v;p.original=original;return S_OK;}
  auto e=epoch(recordingSerial);if(type==D3D12_COMMAND_LIST_TYPE_DIRECT&&recordingEye==1&&e&&e->value==v){++stats.rightWaits;return original(q,r,e->serial);}}
 return original(q,f,v);
}
void Execute(ID3D12CommandQueue* q,UINT count,ID3D12CommandList* const* lists,ExecuteFn original){
 {Guard guard;if(q->GetDesc().Type==D3D12_COMMAND_LIST_TYPE_COMPUTE){auto info=queueInfo(q);if(!info){abortLocked("compute queue capacity");}else{uint64_t serial=0;int eye=-1;for(unsigned i=0;i<count;++i)for(auto& t:tags)if(t.list==lists[i]&&t.serial){if(serial&&(serial!=t.serial||eye!=t.eye)){abortLocked("mixed eye or epoch compute submission");}serial=t.serial;eye=t.eye;}
  if(serial){info->serial=serial;info->eye=eye;++stats.taggedSubmits;}else{auto old=epoch(info->serial);if(!old){info->serial=0;info->eye=-1;}}
  flush(*info,healthy?info->serial:0,healthy?info->eye:-1);
 }}}
 original(q,count,lists);
}
HRESULT Signal(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v,FenceFn original){Guard guard;sample(q,f,v);auto r=healthy?replacement(f,v):nullptr;uint64_t serial=recordingSerial;int eye=recordingEye;
 if(q->GetDesc().Type==D3D12_COMMAND_LIST_TYPE_COMPUTE){auto info=queueInfo(q);if(info){serial=info->serial;eye=info->eye;if(info->count){abortLocked("signal before deferred wait received a command list");r=nullptr;}}}
 auto e=epoch(serial);if(r&&eye==1&&e&&e->value==v){++stats.rightSignals;auto hr=original(q,r,e->serial);if(FAILED(hr)){abortLocked("private queue signal failure");return hr;}}
 return original(q,f,v);
}
bool Poll(){Guard guard;if(!healthy)return false;retire();for(auto& e:epochs)if(e.serial&&e.sealed&&e.ended&&!reached(e)&&GetTickCount64()-e.born>5000){abortLocked("GPU dependency watchdog");break;}return healthy;}
bool Healthy(){Guard guard;return healthy;}
bool Drained(){Guard guard;for(auto& e:epochs)if(e.serial&&(!e.ended||!reached(e)))return false;for(auto& q:queues)if(q.count)return false;return true;}
Stats GetStats(){Guard guard;auto s=stats;s.gates=gateCount;for(auto& e:epochs)if(e.serial)++s.epochs;for(auto& t:tags)if(t.list)++s.tags;return s;}
void Abort(const char* reason){Guard guard;abortLocked(reason);}
}
