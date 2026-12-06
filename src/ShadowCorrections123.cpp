#include "ShadowCorrections123.h"
#include "ShadowVolumes97Code.h"
#include "Lighting103Code.h"
#include "SimpleLighting120Code.h"
#include "ClusterBounds123Code.h"
#include <wrl/client.h>
#include <array>
#include <atomic>
#include <cstring>
using Microsoft::WRL::ComPtr;
namespace ShadowCorrections123 { namespace {
ComPtr<ID3D12Device> device;
LogFn print{};
SRWLOCK lock=SRWLOCK_INIT;
struct State { ID3D12GraphicsCommandList* list{}; ComPtr<ID3D12RootSignature> root; ComPtr<ID3D12PipelineState> pipeline; unsigned target{}; };
struct Cached { ComPtr<ID3D12RootSignature> root; ComPtr<ID3D12PipelineState> pipeline; unsigned kind{};bool attempted{}; };
std::array<State,512> states;
std::array<Cached,32> cache;
std::atomic<bool> enabled{true},lightingEnabled{true},simpleEnabled{true},boundsEnabled{true};
std::atomic<uint64_t> patched{},lightingPatched{};
bool f5Down{},f4Down{},f3Down{},f2Down{};
State* find(ID3D12GraphicsCommandList* list) {
    for(auto& s:states)if(s.list==list)return &s;
    for(auto& s:states)if(!s.list){s.list=list;return &s;}
    return nullptr;
}
unsigned matchesCode(const void* data,size_t bytes){if(!data)return 0;const unsigned char mountain[]={0x44,0x58,0x42,0x43,0xb6,0x07,0xd1,0x46,0xf2,0x6f,0x22,0x01,0xe1,0x90,0xe7,0x36,0xf4,0xa0,0xac,0x83};const unsigned char lighting[]={0x44,0x58,0x42,0x43,0xfc,0x3c,0x00,0x47,0xc2,0x13,0x23,0x16,0xaa,0xb8,0xa5,0x76,0x8f,0xbb,0xfc,0x80};const unsigned char simple[]={0x44,0x58,0x42,0x43,0xe9,0x83,0x09,0x22,0x03,0x6a,0xdd,0x10,0xaa,0xd6,0x49,0x0c,0x33,0x70,0xaf,0x92};__try{if(bytes==8696&&!memcmp(data,mountain,sizeof(mountain)))return 1;if(bytes==23564&&!memcmp(data,lighting,sizeof(lighting)))return 2;if(bytes==13904&&!memcmp(data,simple,sizeof(simple)))return 3;const unsigned char bounds[]={0x44,0x58,0x42,0x43,0x6e,0x58,0x75,0x0d,0x57,0x04,0x4f,0x3a,0xe6,0x34,0x5d,0x4f,0x88,0x83,0x26,0xa0};if(bytes==5344&&!memcmp(data,bounds,sizeof(bounds)))return 4;}__except(EXCEPTION_EXECUTE_HANDLER){}return 0;}
unsigned matches(void* shader){__try{auto blob=*reinterpret_cast<unsigned char**>(static_cast<unsigned char*>(shader)+0xa98);if(!blob)return 0;return matchesCode(*reinterpret_cast<const void**>(blob+8),*reinterpret_cast<size_t*>(blob+0x10));}__except(EXCEPTION_EXECUTE_HANDLER){return 0;}}

}
bool Initialize(ID3D12Device* d,LogFn log) { device=d;print=log;return bool(device); }
ID3D12PipelineState* CreateReplacement(ID3D12RootSignature* root,unsigned kind) {
    if(!root)return nullptr;
    for(auto& c:cache)if(c.root.Get()==root&&c.kind==kind)return c.pipeline.Get();
    for(auto& c:cache)if(!c.attempted) {
        c.attempted=true;c.root=root;c.kind=kind;
        D3D12_COMPUTE_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature=root;if(kind==1)desc.CS={ShadowVolumes97Code,sizeof(ShadowVolumes97Code)};else if(kind==2)desc.CS={Lighting103Code,sizeof(Lighting103Code)};else if(kind==3)desc.CS={SimpleLighting120Code,sizeof(SimpleLighting120Code)};else desc.CS={ClusterBounds123Code,sizeof(ClusterBounds123Code)};
        auto result=device->CreateComputePipelineState(&desc,IID_PPV_ARGS(&c.pipeline));
        if(print)print("SHADOW123 replacement kind=%u pipeline hr=%lx root=%p pso=%p",kind,result,root,c.pipeline.Get());
        return c.pipeline.Get();
    }
    return nullptr;
}
void Reset(ID3D12GraphicsCommandList* list,ID3D12PipelineState* initial) {AcquireSRWLockExclusive(&lock);if(auto s=find(list)){s->root.Reset();s->pipeline=initial;s->target=false;}ReleaseSRWLockExclusive(&lock);}
void Forget(ID3D12GraphicsCommandList* list){AcquireSRWLockExclusive(&lock);for(auto& s:states)if(s.list==list){s={};break;}ReleaseSRWLockExclusive(&lock);}
void Root(ID3D12GraphicsCommandList* list,ID3D12RootSignature* root) {AcquireSRWLockExclusive(&lock);if(auto s=find(list))s->root=root;ReleaseSRWLockExclusive(&lock);}
void Pipeline(ID3D12GraphicsCommandList* list,ID3D12PipelineState* pso) {AcquireSRWLockExclusive(&lock);if(auto s=find(list))s->pipeline=pso;ReleaseSRWLockExclusive(&lock);}
void Bind(ID3D12GraphicsCommandList* list,unsigned stage,void* shader,bool active) {if(stage!=5||!list)return;const unsigned target=active?matches(shader):0;AcquireSRWLockExclusive(&lock);if(auto s=find(list))s->target=target;ReleaseSRWLockExclusive(&lock);}
void SelectBytecode(ID3D12GraphicsCommandList* list,const void* code,size_t bytes,bool active){if(!list)return;const unsigned target=active?matchesCode(code,bytes):0;AcquireSRWLockExclusive(&lock);if(auto s=find(list))s->target=target;ReleaseSRWLockExclusive(&lock);}
void Dispatch(ID3D12GraphicsCommandList* list,UINT x,UINT y,UINT z,DispatchFn original,PipelineFn setPipeline) {
    ComPtr<ID3D12PipelineState> native,replacement;unsigned kind{};
    {
        AcquireSRWLockExclusive(&lock);
        if(auto s=find(list);s&&s->target&&s->root&&s->pipeline&&((s->target==1&&enabled.load())||(s->target==2&&lightingEnabled.load())||(s->target==3&&simpleEnabled.load())||(s->target==4&&boundsEnabled.load()))){kind=s->target;native=s->pipeline;replacement=CreateReplacement(s->root.Get(),kind);}
        ReleaseSRWLockExclusive(&lock);
    }
    if(!replacement){original(list,x,y,z);return;}
    setPipeline(list,replacement.Get());
    original(list,x,y,z);
    setPipeline(list,native.Get());
    const auto n=kind==1?++patched:++lightingPatched;
    if(print&&(n<=4||n%7200==0))print("SHADOW123 corrected kind=%u dispatch=%llu groups=%u,%u,%u original PSO restored",kind,n,x,y,z);
}
void Poll(){const bool f2=(GetAsyncKeyState(VK_F2)&0x8000)!=0;if(f2&&!f2Down){boundsEnabled=!boundsEnabled.load();if(print)print("SHADOW123 cluster bounds correction=%u F2 toggled",boundsEnabled.load());}f2Down=f2;const bool f3=(GetAsyncKeyState(VK_F3)&0x8000)!=0;if(f3&&!f3Down){simpleEnabled=!simpleEnabled.load();if(print)print("SHADOW123 simple lighting correction=%u F3 toggled",simpleEnabled.load());}f3Down=f3;const bool f4=(GetAsyncKeyState(VK_F4)&0x8000)!=0;if(f4&&!f4Down){const bool value=!lightingEnabled.load();lightingEnabled=value;if(print)print("SHADOW123 lighting correction=%u F4 toggled",value);}f4Down=f4;const bool down=(GetAsyncKeyState(VK_F5)&0x8000)!=0;if(down&&!f5Down){const bool value=!enabled.load();enabled=value;if(print)print("SHADOW123 mountain correction=%u F5 toggled",value);}f5Down=down;}
}
