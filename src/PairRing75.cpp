#include "PairRing75.h"
#include <windows.h>
#include <wrl/client.h>
#include <array>
#include <atomic>
using Microsoft::WRL::ComPtr;
namespace PairRing {namespace {
SRWLOCK mutex=SRWLOCK_INIT;ComPtr<ID3D12Device> device;ComPtr<ID3D12Fence> ready;LogFn print{};uint64_t nextReady{},published{};
// Free, recording, awaiting game submission, ready, owned by consumer, GPU consumer pending.
struct Slot {unsigned state{};ComPtr<ID3D12Resource> texture;uint64_t frame{},readyValue{},doneValue{};ID3D12CommandList* rightList{};ComPtr<ID3D12Fence> done;unsigned mask{},width{},height{};Tracking75::Metadata metadata;};std::array<Slot,4> slots;
thread_local int recording=-1;thread_local Tracking75::Metadata nextMetadata;
struct Guard {Guard(){AcquireSRWLockExclusive(&mutex);}~Guard(){ReleaseSRWLockExclusive(&mutex);}};
D3D12_RESOURCE_BARRIER transition(ID3D12Resource* r,unsigned sub,D3D12_RESOURCE_STATES from,D3D12_RESOURCE_STATES to){D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition={r,sub,from,to};return b;}
void poll(){
 const auto nativeCompleted=ready?ready->GetCompletedValue():0;
 // A frame released without composition (for example shouldRender=false) still owns native GPU writes.
 for(auto& s:slots)if(s.state==5&&s.done&&nativeCompleted>=s.readyValue&&s.done->GetCompletedValue()>=s.doneValue){s.done.Reset();s.state=0;}
}
}
bool Initialize(ID3D12Device* d,LogFn l){Guard guard;device=d;print=l;return SUCCEEDED(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&ready)));}
void Metadata(const Tracking75::Metadata& metadata){nextMetadata=metadata;}
bool Record(ID3D12GraphicsCommandList* list,ID3D12Resource* source,uint64_t frame,int eye){if(!source||!list||eye<0||eye>1)return false;Guard guard;poll();auto d=source->GetDesc();if(d.Dimension!=D3D12_RESOURCE_DIMENSION_TEXTURE2D||d.DepthOrArraySize!=1||d.SampleDesc.Count!=1||d.MipLevels!=1||d.Width<16||d.Width>8192||d.Height<16||d.Height>8192||(d.Format!=DXGI_FORMAT_R8G8B8A8_UNORM&&d.Format!=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB))return false;
 if(eye==0){recording=-1;for(unsigned i=0;i<slots.size();++i)if(slots[i].state==0){recording=int(i);break;}if(recording<0)return false;auto& s=slots[recording];
  if(!s.texture||s.width!=d.Width||s.height!=d.Height){d.DepthOrArraySize=2;d.Flags=D3D12_RESOURCE_FLAG_NONE;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;D3D12_HEAP_PROPERTIES h{};h.Type=D3D12_HEAP_TYPE_DEFAULT;s.texture.Reset();if(FAILED(device->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_COMMON,nullptr,IID_PPV_ARGS(&s.texture)))){recording=-1;return false;}s.width=unsigned(d.Width);s.height=d.Height;}
  s.frame=frame;s.metadata=nextMetadata;s.mask=0;s.state=1;
 }
 if(recording<0)return false;auto& s=slots[recording];if(s.state!=1||s.frame!=frame||s.width!=d.Width||s.height!=d.Height){if(s.state==1)s.state=0;recording=-1;return false;}
 auto b=transition(s.texture.Get(),unsigned(eye),D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_COPY_DEST);list->ResourceBarrier(1,&b);
 D3D12_TEXTURE_COPY_LOCATION src{};src.pResource=source;src.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;D3D12_TEXTURE_COPY_LOCATION dst{};dst.pResource=s.texture.Get();dst.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.SubresourceIndex=eye;list->CopyTextureRegion(&dst,0,0,0,&src,nullptr);
 b=transition(s.texture.Get(),unsigned(eye),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_COMMON);list->ResourceBarrier(1,&b);s.mask|=1u<<eye;
 if(eye==1){if(s.mask!=3){s.state=0;recording=-1;return false;}s.rightList=list;s.state=2;recording=-1;}
 return true;
}
void Submitted(ID3D12CommandQueue* q,UINT n,ID3D12CommandList* const* lists){if(q->GetDesc().Type!=D3D12_COMMAND_LIST_TYPE_DIRECT)return;Guard guard;for(auto& s:slots)if(s.state==2){bool found=false;for(UINT i=0;i<n;++i)if(lists[i]==s.rightList)found=true;if(!found)continue;s.readyValue=++nextReady;auto hr=q->Signal(ready.Get(),s.readyValue);if(SUCCEEDED(hr)){s.state=3;++published;if(print&&(published<=2||published%120==0))print("PAIR64 published=%llu sourceFrame=%llu eyeMask=%u width=%u height=%u",published,s.frame,s.mask,s.width,s.height);}else{s.state=0;if(print)print("PAIR64 native ready signal failed=%lx",hr);}}}
bool Acquire(Pair& p){Guard guard;poll();auto completed=ready->GetCompletedValue();if(completed==UINT64_MAX)return false;int selected=-1;for(unsigned i=0;i<slots.size();++i)if(slots[i].state==3&&slots[i].readyValue<=completed&&(selected<0||slots[i].frame>slots[selected].frame))selected=int(i);if(selected<0)return false;
 for(unsigned i=0;i<slots.size();++i)if(int(i)!=selected&&slots[i].state==3&&slots[i].readyValue<=completed)slots[i].state=0;
 auto& s=slots[selected];s.state=4;p={s.texture.Get(),s.frame,s.readyValue,unsigned(selected),s.width,s.height,s.metadata};return true;
}
bool AcquireQueued(Pair& p,ID3D12CommandQueue* consumer){
 if(!consumer)return false;
 Guard guard;poll();const auto completed=ready->GetCompletedValue();if(completed==UINT64_MAX)return false;
 int selected=-1;for(unsigned i=0;i<slots.size();++i)if(slots[i].state==3&&(selected<0||slots[i].frame>slots[selected].frame))selected=int(i);
 if(selected<0)return false;auto& s=slots[selected];
 // Submitted() has already queued the native signal. Never wait for an unsubmitted producer.
 if(FAILED(consumer->Wait(ready.Get(),s.readyValue)))return false;
 // Discarded pairs may still be in flight. Keep their storage until their native signal completes.
 for(unsigned i=0;i<slots.size();++i)if(int(i)!=selected&&slots[i].state==3){auto& old=slots[i];old.done=ready;old.doneValue=old.readyValue;old.state=5;}
 
 s.state=4;p={s.texture.Get(),s.frame,s.readyValue,unsigned(selected),s.width,s.height,s.metadata};return true;
}
void Consumed(unsigned slot,ID3D12Fence* done,uint64_t value){Guard guard;if(slot>=slots.size()||slots[slot].state!=4)return;auto& s=slots[slot];s.done=done;s.doneValue=value;s.state=5;}
void Poll(){Guard guard;poll();}
uint64_t Published(){Guard guard;return published;}
}
