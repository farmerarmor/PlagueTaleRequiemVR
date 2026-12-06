#include <windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdarg>
#include <vector>
#include "StereoSync62.h"
#include <array>
using Microsoft::WRL::ComPtr;
void log(const char* f,...){va_list a;va_start(a,f);vprintf(f,a);va_end(a);puts("");}
void execute(ID3D12CommandQueue* q,UINT n,ID3D12CommandList* const* lists){q->ExecuteCommandLists(n,lists);}
HRESULT STDMETHODCALLTYPE signal(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v){return q->Signal(f,v);}
HRESULT STDMETHODCALLTYPE wait(ID3D12CommandQueue* q,ID3D12Fence* f,UINT64 v){return q->Wait(f,v);}
int main(int argc,char** argv){const bool abortScenario=false;constexpr unsigned Batch=12,Total=240;
 ComPtr<ID3D12Device> d;if(FAILED(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&d))))return 1;
 ComPtr<ID3D12CommandQueue> gfx,compute;D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;if(FAILED(d->CreateCommandQueue(&q,IID_PPV_ARGS(&gfx))))return 2;q.Type=D3D12_COMMAND_LIST_TYPE_COMPUTE;if(FAILED(d->CreateCommandQueue(&q,IID_PPV_ARGS(&compute))))return 3;
 auto buffer=[&](D3D12_HEAP_TYPE type,D3D12_RESOURCE_STATES state,ComPtr<ID3D12Resource>& out){D3D12_HEAP_PROPERTIES h{};h.Type=type;D3D12_RESOURCE_DESC r{};r.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;r.Width=65536;r.Height=1;r.DepthOrArraySize=1;r.MipLevels=1;r.SampleDesc.Count=1;r.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&r,state,nullptr,IID_PPV_ARGS(&out));};
 ComPtr<ID3D12Resource> upload,geometry,light,readback;
 if(FAILED(buffer(D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ,upload))||FAILED(buffer(D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COMMON,geometry))||FAILED(buffer(D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COMMON,light))||FAILED(buffer(D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST,readback)))return 4;
 unsigned* words{};D3D12_RANGE none{};if(FAILED(upload->Map(0,&none,reinterpret_cast<void**>(&words))))return 5;for(unsigned i=0;i<Total;++i){words[i*2]=123+i;words[i*2+1]=456+i;}upload->Unmap(0,nullptr);
 std::array<ComPtr<ID3D12CommandAllocator>,Batch*6> alloc;std::array<ComPtr<ID3D12GraphicsCommandList>,Batch*6> lists;
 for(unsigned i=0;i<Batch*6;++i){auto type=i%6<4?D3D12_COMMAND_LIST_TYPE_DIRECT:D3D12_COMMAND_LIST_TYPE_COMPUTE;if(FAILED(d->CreateCommandAllocator(type,IID_PPV_ARGS(&alloc[i])))||FAILED(d->CreateCommandList(0,type,alloc[i].Get(),nullptr,IID_PPV_ARGS(&lists[i]))))return 6;if(FAILED(lists[i]->Close()))return 7;}
 ComPtr<ID3D12Fence> geometryReady,lightingReady,done;if(FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&geometryReady)))||FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&lightingReady)))||FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&done))))return 8;

 StereoSync::Initialize(d.Get(),log);
 ComPtr<ID3D12Fence> transitionA,transitionB;
 if(FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&transitionA)))||FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&transitionB))))return 26;
 if(argc>1){
  if(!StereoSync::Begin(999))return 27;StereoSync::SetEye(0);StereoSync::Tag(lists[4].Get());StereoSync::Reset(lists[4].Get());
  StereoSync::Signal(gfx.Get(),transitionA.Get(),5537085,signal);StereoSync::Signal(gfx.Get(),transitionB.Get(),2734101,signal);StereoSync::SetEye(1);
  if(StereoSync::Healthy())return 28;
  puts("PASS tagged/incomplete scene still rejected after command-list Reset; native-only exception is scoped");return 0;
 }

 for(unsigned start=0;start<Total;start+=Batch){
  // The loading screen produces no scene-compute fences.
  if(!StereoSync::Begin(10000+start))return 23;
  StereoSync::SetEye(0);StereoSync::SetEye(1);StereoSync::End();
  if(!StereoSync::Poll()||!StereoSync::Healthy())return 24;
  // Main-menu transition observed in-game: two native fences with unrelated
  // progress values, without a per-eye scene compute recording.
  if(!StereoSync::Begin(20000+start))return 29;StereoSync::SetEye(0);
  StereoSync::Signal(gfx.Get(),transitionA.Get(),5537085+start,signal);StereoSync::Signal(gfx.Get(),transitionB.Get(),2734101+start,signal);
  StereoSync::SetEye(1);if(!StereoSync::Healthy())return 30;
  StereoSync::Signal(gfx.Get(),transitionA.Get(),5537085+start,signal);StereoSync::Signal(gfx.Get(),transitionB.Get(),2734101+start,signal);StereoSync::End();
  if(!StereoSync::Poll())return 31;
  // A new scene creates fresh native fences and restarts its native values.
  geometryReady.Reset();lightingReady.Reset();
  if(FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&geometryReady)))||
     FAILED(d->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&lightingReady))))return 25;

  auto submit=[&](ID3D12CommandQueue* queue,unsigned i){ID3D12CommandList* one=lists[i].Get();StereoSync::Execute(queue,1,&one,execute);};
  for(unsigned k=0;k<Batch;++k){unsigned frame=start+k;for(unsigned j=0;j<6;++j){unsigned index=k*6+j;StereoSync::Reset(lists[index].Get());if(FAILED(alloc[index]->Reset())||FAILED(lists[index]->Reset(alloc[index].Get(),nullptr)))return 14;
   if(j==0||j==2)lists[index]->CopyBufferRegion(geometry.Get(),0,upload.Get(),frame*8+(j==0?0:4),4);
   else if(j==1||j==3)lists[index]->CopyBufferRegion(readback.Get(),frame*8+(j==1?0:4),light.Get(),0,4);
   else lists[index]->CopyBufferRegion(light.Get(),0,geometry.Get(),0,4);if(FAILED(lists[index]->Close()))return 15;
  }
  if(!StereoSync::Begin(frame))return 16;StereoSync::SetEye(0);StereoSync::Tag(lists[k*6+4].Get());
  const UINT64 value=77+frame%Batch;submit(gfx.Get(),k*6);StereoSync::Signal(gfx.Get(),geometryReady.Get(),value,signal);StereoSync::Wait(gfx.Get(),lightingReady.Get(),value,wait);submit(gfx.Get(),k*6+1);
  StereoSync::SetEye(1);if(!StereoSync::Healthy())return 17;StereoSync::Tag(lists[k*6+5].Get());
  submit(gfx.Get(),k*6+2);StereoSync::Signal(gfx.Get(),geometryReady.Get(),value,signal);StereoSync::Wait(gfx.Get(),lightingReady.Get(),value,wait);submit(gfx.Get(),k*6+3);StereoSync::End();
  }
  // Submit twelve frames of both compute eyes only after their graphics work was recorded.
  for(unsigned k=0;k<Batch;++k){const UINT64 value=77+k;
   StereoSync::Wait(compute.Get(),geometryReady.Get(),value,wait);submit(compute.Get(),k*6+4);StereoSync::Signal(compute.Get(),lightingReady.Get(),value,signal);
   if(abortScenario&&k==0&&start==0)continue;
   StereoSync::Wait(compute.Get(),geometryReady.Get(),value,wait);submit(compute.Get(),k*6+5);StereoSync::Signal(compute.Get(),lightingReady.Get(),value,signal);
  }
  gfx->Signal(done.Get(),start+Batch);HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);done->SetEventOnCompletion(start+Batch,event);auto waited=WaitForSingleObject(event,abortScenario?200:5000);
  if(abortScenario){if(waited!=WAIT_TIMEOUT){puts("FAIL abort fixture did not establish an outstanding private wait");CloseHandle(event);return 18;}StereoSync::Abort("fixture missing right compute");waited=WaitForSingleObject(event,5000);}
  CloseHandle(event);if(waited!=WAIT_OBJECT_0){StereoSync::Abort("fixture timeout");puts("FAIL GPU completion timeout");return 19;}
  if(abortScenario)break;if(!StereoSync::Poll())return 20;
 }
 unsigned mismatches=0;D3D12_RANGE range{0,Total*8};if(FAILED(readback->Map(0,&range,reinterpret_cast<void**>(&words))))return 21;
 if(!abortScenario)for(unsigned i=0;i<Total;++i){if(words[i*2]!=123+i||words[i*2+1]!=456+i){if(mismatches++<4)printf("mismatch frame=%u left=%u right=%u\n",i,words[i*2],words[i*2+1]);}}
 readback->Unmap(0,&none);auto st=StereoSync::GetStats();auto healthy=d->GetDeviceRemovedReason();printf("pairs=%llu sealed=%llu retired=%llu epochs=%u tags=%u gates=%u rightWaits=%llu rightSignals=%llu mismatches=%u device=%lx\n",st.pairs,st.sealed,st.retired,st.epochs,st.tags,st.gates,st.rightWaits,st.rightSignals,mismatches,healthy);
 if(mismatches||FAILED(healthy)||(!abortScenario&&(st.retired!=Total+2*Total/Batch||st.epochs||st.tags||st.gates!=2)))return 22;
 puts(abortScenario?"PASS continuous private-wait abort recovery":"PASS 20 loading screens, 20 mixed-counter menu frames, 20 scene fence replacements, restarted native values, 240 stereo pairs and bounded private gates");return 0;
}
