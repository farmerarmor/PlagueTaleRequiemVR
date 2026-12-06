#include "Hud137.h"
#include "Subtitles138.h"
#include "ContinuousCapture62.h"
#include "ShadowCorrections123.h"
#include "ShaderHunter139.h"
#include "PairRing75.h"
#include "OpenXR78.h"
#include "TrackedCamera78.h"
#include "StereoSync62.h"
#include "NativeSettings88.h"
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <vector>
#include "MinHook.h"
using Microsoft::WRL::ComPtr;
namespace Capture {
namespace {
uintptr_t game{};wchar_t folder[32768]{};LogFn print{};
ComPtr<ID3D12Device> device;
using ExecuteFn=void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*,UINT,ID3D12CommandList* const*);
ExecuteFn originalExecute{};
using TransitionFn=void(*)(void*,void*,void*,UINT,int);
using FlushFn=void(*)(void*,ID3D12GraphicsCommandList*);
std::atomic<bool> dimensionFault{};thread_local unsigned publishedMask{};thread_local bool trial{};thread_local int trialEye{-1};thread_local unsigned clears{};
template<class T>T read(const void* p,size_t offset,T fallback={}){__try{return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+offset);}__except(EXCEPTION_EXECUTE_HANDLER){return fallback;}}

using FenceFn=HRESULT(STDMETHODCALLTYPE*)(ID3D12CommandQueue*,ID3D12Fence*,UINT64);FenceFn signalOriginal{},waitOriginal{};
HRESULT STDMETHODCALLTYPE signalHook(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v){return StereoSync::Signal(q,f,v,signalOriginal);}
HRESULT STDMETHODCALLTYPE waitHook(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v){return StereoSync::Wait(q,f,v,waitOriginal);}
using BindingFn=void(*)(void*,void*,unsigned,void*,void*,bool);BindingFn bindingOriginal{},primaryBindingOriginal{};
void bindingHook(void* context,void* table,unsigned stage,void* shader,void* heap,bool flag){bindingOriginal(context,table,stage,shader,heap,flag);if(stage!=5)Hunter::Native(read<ID3D12GraphicsCommandList*>(context,0xa68),stage,shader);Hud137::Native(read<ID3D12GraphicsCommandList*>(context,0xa68),stage,shader,table);if(trial)StereoSync::Tag(read<ID3D12CommandList*>(context,0xa68));}
void primaryBindingHook(void* context,void* table,unsigned stage,void* shader,void* heap,bool flag){primaryBindingOriginal(context,table,stage,shader,heap,flag);Hunter::Native(read<ID3D12GraphicsCommandList*>(context,0x16b0),stage,shader);Hud137::Native(read<ID3D12GraphicsCommandList*>(context,0x16b0),stage,shader,table);}
using DrawFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,UINT,UINT,UINT,UINT);DrawFn drawOriginal{};
using IndexedFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,UINT,UINT,UINT,INT,UINT);IndexedFn indexedOriginal{};
using ClearFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12PipelineState*);ClearFn clearOriginal{};
using IndirectFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12CommandSignature*,UINT,ID3D12Resource*,UINT64,ID3D12Resource*,UINT64);IndirectFn indirectOriginal{};
using BundleFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12GraphicsCommandList*);BundleFn bundleOriginal{};
Hud137::ViewportFn viewportOriginal{};Hud137::ScissorFn scissorOriginal{};
void STDMETHODCALLTYPE viewportHook(ID3D12GraphicsCommandList* list,UINT n,const D3D12_VIEWPORT* v){viewportOriginal(list,n,v);Hud137::Viewports(list,n,v);}
void STDMETHODCALLTYPE scissorHook(ID3D12GraphicsCommandList* list,UINT n,const D3D12_RECT* r){scissorOriginal(list,n,r);Hud137::Scissors(list,n,r);}
bool fitHud(ID3D12GraphicsCommandList* list){unsigned w{},h{};return trial&&trialEye>=0&&trialEye<=1&&RequiemXR::ProjectionEnabled()&&NativeSettings88::ExpectedSize(w,h)&&Hud137::Before(list,TrackedCamera::Metadata(),trialEye,w,h,viewportOriginal,scissorOriginal);}
void STDMETHODCALLTYPE drawHook(ID3D12GraphicsCommandList* list,UINT a,UINT b,UINT c,UINT d){if(!Hunter::Suppress(list,false)){const bool changed=fitHud(list);drawOriginal(list,a,b,c,d);if(changed)Hud137::After(list,viewportOriginal,scissorOriginal);}}
void STDMETHODCALLTYPE indexedHook(ID3D12GraphicsCommandList* list,UINT a,UINT b,UINT c,INT d,UINT e){if(!Hunter::Suppress(list,false)){const bool changed=fitHud(list);indexedOriginal(list,a,b,c,d,e);if(changed)Hud137::After(list,viewportOriginal,scissorOriginal);}}
void STDMETHODCALLTYPE clearHook(ID3D12GraphicsCommandList* list,ID3D12PipelineState* pso){clearOriginal(list,pso);Hunter::Clear(list);Hud137::Reset(list);}
void STDMETHODCALLTYPE indirectHook(ID3D12GraphicsCommandList* list,ID3D12CommandSignature* sig,UINT a,ID3D12Resource* b,UINT64 c,ID3D12Resource* d,UINT64 e){if(!Hunter::Indirect(list))indirectOriginal(list,sig,a,b,c,d,e);}
void STDMETHODCALLTYPE bundleHook(ID3D12GraphicsCommandList* list,ID3D12GraphicsCommandList* bundle){Hunter::Bundle();bundleOriginal(list,bundle);}
using SetupFn=uintptr_t(*)(void*);SetupFn setupOriginal{};
uintptr_t setupHook(void* context){auto result=setupOriginal(context);auto blob=read<void*>(context,0x1858);auto code=read<const void*>(blob,8);auto bytes=read<size_t>(blob,0x10);auto list=read<ID3D12GraphicsCommandList*>(context,0xa68);Hunter::ActualCompute(list,code,bytes);ShadowCorrections123::SelectBytecode(list,code,bytes,trial&&trialEye>=0&&trialEye<=1);return result;}
using TaskFn=bool(*)(void*,void*);TaskFn taskOriginal{};
bool taskHook(void* context,void* command){if(trial)StereoSync::Tag(read<ID3D12CommandList*>(context,0xa68));return taskOriginal(context,command);}
using ResetFn=HRESULT(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12CommandAllocator*,ID3D12PipelineState*);ResetFn resetOriginal{};
HRESULT STDMETHODCALLTYPE resetHook(ID3D12GraphicsCommandList* list,ID3D12CommandAllocator* alloc,ID3D12PipelineState* state){auto hr=resetOriginal(list,alloc,state);if(SUCCEEDED(hr)){StereoSync::Reset(list);ShadowCorrections123::Reset(list,state);Hunter::Clear(list);Hud137::Reset(list);}return hr;}
using CloseFn=HRESULT(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*);CloseFn closeOriginal{};
HRESULT STDMETHODCALLTYPE closeHook(ID3D12GraphicsCommandList* list){auto hr=closeOriginal(list);if(SUCCEEDED(hr)){ShadowCorrections123::Forget(list);Hunter::Forget(list);Hud137::Forget(list);}return hr;}
using DispatchFn=ShadowCorrections123::DispatchFn;DispatchFn dispatchOriginal{};
using PipelineFn=ShadowCorrections123::PipelineFn;PipelineFn pipelineOriginal{};
using RootFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12RootSignature*);RootFn rootOriginal{};
void STDMETHODCALLTYPE pipelineHook(ID3D12GraphicsCommandList* list,ID3D12PipelineState* pso){pipelineOriginal(list,pso);ShadowCorrections123::Pipeline(list,pso);}
void STDMETHODCALLTYPE rootHook(ID3D12GraphicsCommandList* list,ID3D12RootSignature* root){rootOriginal(list,root);ShadowCorrections123::Root(list,root);}
void STDMETHODCALLTYPE dispatchHook(ID3D12GraphicsCommandList* list,UINT x,UINT y,UINT z){if(!Hunter::Suppress(list,true))ShadowCorrections123::Dispatch(list,x,y,z,dispatchOriginal,pipelineOriginal);}
void STDMETHODCALLTYPE executeHook(ID3D12CommandQueue* queue,UINT count,ID3D12CommandList* const* lists){
 StereoSync::Execute(queue,count,lists,originalExecute);
 PairRing::Submitted(queue,count,lists);

}
}

bool Initialize(void* renderer,uintptr_t base,const wchar_t* directory,LogFn log){
 game=base;print=log;wcscpy_s(folder,directory);
 auto native=read<ID3D12Device*>(renderer,0x30130);if(!native)return false;
 if(FAILED(native->QueryInterface(IID_PPV_ARGS(&device))))return false;
 if(!Hud137::Initialize(base,directory,log))return false;
 wchar_t hunterDirectory[32768];GetModuleFileNameW(nullptr,hunterDirectory,32768);auto hunterSlash=wcsrchr(hunterDirectory,wchar_t(92));if(!hunterSlash)return false;*hunterSlash=0;if(!Hunter::Initialize(hunterDirectory,log)||!ShadowCorrections123::Initialize(device.Get(),log))return false;
 if(!StereoSync::Initialize(device.Get(),log)||!PairRing::Initialize(device.Get(),log)||!RequiemXR::Initialize(device.Get(),log))return false;
 D3D12_COMMAND_QUEUE_DESC desc{};desc.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;ComPtr<ID3D12CommandQueue> temporary;
 if(FAILED(device->CreateCommandQueue(&desc,IID_PPV_ARGS(&temporary))))return false;
 auto queueVt=*reinterpret_cast<void***>(temporary.Get());
 if(MH_CreateHook(queueVt[14],reinterpret_cast<void*>(signalHook),reinterpret_cast<void**>(&signalOriginal))!=MH_OK||MH_CreateHook(queueVt[15],reinterpret_cast<void*>(waitHook),reinterpret_cast<void**>(&waitOriginal))!=MH_OK)return false;
 D3D12_COMMAND_QUEUE_DESC cd{};cd.Type=D3D12_COMMAND_LIST_TYPE_COMPUTE;ComPtr<ID3D12CommandQueue> cq;if(FAILED(device->CreateCommandQueue(&cd,IID_PPV_ARGS(&cq))))return false;auto cvt=*reinterpret_cast<void***>(cq.Get());if(cvt[10]!=queueVt[10]||cvt[14]!=queueVt[14]||cvt[15]!=queueVt[15]){print("continuous queue implementations differ; refusing unobserved queue path");return false;}
 void* execute=queueVt[10];auto status=MH_CreateHook(execute,reinterpret_cast<void*>(executeHook),reinterpret_cast<void**>(&originalExecute));print("capture ExecuteCommandLists hook status=%d address=%p",status,execute);if(status!=MH_OK)return false;
 ComPtr<ID3D12CommandAllocator> alloc;ComPtr<ID3D12GraphicsCommandList> list;
 if(FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&alloc))) || FAILED(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,alloc.Get(),nullptr,IID_PPV_ARGS(&list))))return false;
 auto vt=*reinterpret_cast<void***>(list.Get());

 const unsigned char bindingSig[]={0x48,0x89,0x5c,0x24,0x08};const unsigned char taskSig[]={0x40,0x53,0x56,0x48,0x83,0xec,0x48};
 if(memcmp(reinterpret_cast<void*>(game+0xbeebc0),bindingSig,sizeof(bindingSig))||memcmp(reinterpret_cast<void*>(game+0xc67570),bindingSig,sizeof(bindingSig))||memcmp(reinterpret_cast<void*>(game+0xc17810),taskSig,sizeof(taskSig)))return false;
 const unsigned char setupSig[]={0x40,0x56,0x57,0x48,0x83,0xec,0x58};if(memcmp(reinterpret_cast<void*>(game+0xc66ad0),setupSig,sizeof(setupSig)))return false;return MH_CreateHook(vt[21],reinterpret_cast<void*>(viewportHook),reinterpret_cast<void**>(&viewportOriginal))==MH_OK&&MH_CreateHook(vt[22],reinterpret_cast<void*>(scissorHook),reinterpret_cast<void**>(&scissorOriginal))==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(game+0xc66ad0),reinterpret_cast<void*>(setupHook),reinterpret_cast<void**>(&setupOriginal))==MH_OK&&MH_CreateHook(vt[11],reinterpret_cast<void*>(clearHook),reinterpret_cast<void**>(&clearOriginal))==MH_OK&&MH_CreateHook(vt[12],reinterpret_cast<void*>(drawHook),reinterpret_cast<void**>(&drawOriginal))==MH_OK&&MH_CreateHook(vt[13],reinterpret_cast<void*>(indexedHook),reinterpret_cast<void**>(&indexedOriginal))==MH_OK&&MH_CreateHook(vt[27],reinterpret_cast<void*>(bundleHook),reinterpret_cast<void**>(&bundleOriginal))==MH_OK&&MH_CreateHook(vt[59],reinterpret_cast<void*>(indirectHook),reinterpret_cast<void**>(&indirectOriginal))==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(game+0xbeebc0),reinterpret_cast<void*>(primaryBindingHook),reinterpret_cast<void**>(&primaryBindingOriginal))==MH_OK&&MH_CreateHook(vt[9],reinterpret_cast<void*>(closeHook),reinterpret_cast<void**>(&closeOriginal))==MH_OK&&MH_CreateHook(vt[14],reinterpret_cast<void*>(dispatchHook),reinterpret_cast<void**>(&dispatchOriginal))==MH_OK&&MH_CreateHook(vt[25],reinterpret_cast<void*>(pipelineHook),reinterpret_cast<void**>(&pipelineOriginal))==MH_OK&&MH_CreateHook(vt[29],reinterpret_cast<void*>(rootHook),reinterpret_cast<void**>(&rootOriginal))==MH_OK&&MH_CreateHook(vt[10],reinterpret_cast<void*>(resetHook),reinterpret_cast<void**>(&resetOriginal))==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(game+0xc67570),reinterpret_cast<void*>(bindingHook),reinterpret_cast<void**>(&bindingOriginal))==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(game+0xc17810),reinterpret_cast<void*>(taskHook),reinterpret_cast<void**>(&taskOriginal))==MH_OK;

}

bool Record(void* renderer,unsigned index,uint64_t frame,int eye){
 if(!trial||eye<0||eye>1||(publishedMask&(1u<<eye)))return false;auto pairMetadata=TrackedCamera::Metadata();if(!pairMetadata.sample.valid)return false;
 auto desc=read<void*>(renderer,0x14dcb0);auto wrapper=read<void*>(desc,0x30);auto list=read<ID3D12GraphicsCommandList*>(renderer,0x335f0);auto raw=read<ID3D12Resource*>(wrapper,0x48);
 if(!list||!raw||read<uintptr_t>(wrapper,0)!=game+0x1a35ee8)return false;
 unsigned ew{},eh{};if(NativeSettings88::ExpectedSize(ew,eh)){auto d=raw->GetDesc();if(d.Width!=ew||d.Height!=eh){if(!dimensionFault.exchange(true))print("snapshot RESOLUTION88 waiting for final source=%llux%u expected=%ux%u",d.Width,d.Height,ew,eh);return false;}}
 if(dimensionFault.exchange(false))print("snapshot RESOLUTION88 source restored after loading");
 auto context=static_cast<unsigned char*>(renderer)+0x31f40;
 reinterpret_cast<TransitionFn>(game+0xc4b500)(read<void*>(context,0xaf20),context+0xaf28,wrapper,D3D12_RESOURCE_STATE_COPY_SOURCE,-1);
 reinterpret_cast<FlushFn>(game+0xc4ad20)(context+0xaf28,list);
 PairRing::Metadata(TrackedCamera::Metadata());
 const bool ok=PairRing::Record(list,raw,frame,eye);publishedMask|=1u<<eye;return ok;
}
bool BeginFrame(uint64_t frame){Hunter::Begin(frame);if(!StereoSync::Begin(frame))return false;TrackedCamera::BeginPair();trial=true;publishedMask=0;trialEye=-1;return true;}
bool ResultsSucceeded(){auto st=StereoSync::GetStats();const auto submitted=RequiemXR::SubmittedPairs();print("Runtime transport result pairs=%llu sealed=%llu retired=%llu epochs=%u gates=%u tags=%u failures=%llu published=%llu XRsubmitted=%llu",st.pairs,st.sealed,st.retired,st.epochs,st.gates,st.tags,st.failures,PairRing::Published(),submitted);return st.sealed>0&&st.failures==0&&submitted>0;}
void Trial(bool active){trial=active;trialEye=-1;if(!active){StereoSync::End();Hunter::End();}}
void Eye(int eye){trialEye=eye;StereoSync::SetEye(eye);Hunter::Eye(eye);}
bool Healthy(){return StereoSync::Healthy();}
bool Drained(){return StereoSync::Drained();}
void Abort(){StereoSync::Abort("XR transport observer stop");}
void Poll(){Subtitles138::Poll();Hud137::Poll();Hunter::Poll();ShadowCorrections123::Poll();StereoSync::Poll();PairRing::Poll();}
}
