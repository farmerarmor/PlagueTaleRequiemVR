#include "ProjectionCompose75.h"
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <cstring>
#include <climits>
using Microsoft::WRL::ComPtr;
namespace ProjectionCompose75 {namespace {
ComPtr<ID3D12Device> device;ComPtr<ID3D12RootSignature> root;ComPtr<ID3D12PipelineState> pipeline;ComPtr<ID3D12DescriptorHeap> resources,rtvs;unsigned count{};UINT srvStride{},rtvStride{};LogFn print{};
const char shader[]=R"(
Texture2DArray<float4> source : register(t0);SamplerState linearClamp : register(s0);
cbuffer Params : register(b0){float4 outputTan;float4 inputTan;float4 axisX;float4 axisY;float4 axisZ;float4 details;}
struct V {float4 pos:SV_Position;float2 uv:TEXCOORD0;};
V VS(uint i:SV_VertexID){V v;v.uv=float2((i<<1)&2,i&2);v.pos=float4(v.uv.x*2-1,1-v.uv.y*2,0,1);return v;}
float3 decode(float3 s){return float3(s.r<=.04045?s.r/12.92:pow((s.r+.055)/1.055,2.4),s.g<=.04045?s.g/12.92:pow((s.g+.055)/1.055,2.4),s.b<=.04045?s.b/12.92:pow((s.b+.055)/1.055,2.4));}
float4 PS(V v):SV_Target{
 float3 ray=float3(lerp(outputTan.x,outputTan.y,v.uv.x),lerp(outputTan.z,outputTan.w,v.uv.y),-1);
 float3 src=axisX.xyz*ray.x+axisY.xyz*ray.y+axisZ.xyz*ray.z;if(src.z>=-.000001)return float4(0,0,0,1);
 float2 tangent=src.xy/-src.z;float2 uv=float2((tangent.x-inputTan.x)/(inputTan.y-inputTan.x),(inputTan.z-tangent.y)/(inputTan.z-inputTan.w));
 if(any(uv<0)||any(uv>1))return float4(0,0,0,1);
 float2 p=abs((uv-.5)*details.xy);if(details.w>.5&&((p.x<2&&p.y<55)||(p.y<2&&p.x<55)))return float4(0,1,0,1);
 return float4(decode(source.SampleLevel(linearClamp,float3(uv,details.z),0).rgb),1);
})";
bool compiled(const char* entry,const char* target,ComPtr<ID3DBlob>& blob){ComPtr<ID3DBlob> errors;auto hr=D3DCompile(shader,sizeof(shader)-1,"ProjectionCompose75",nullptr,nullptr,entry,target,D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&blob,&errors);if(FAILED(hr)&&print)print("COMPOSE75 compile %s hr=%lx %.*s",entry,hr,errors?int(errors->GetBufferSize()):0,errors?static_cast<const char*>(errors->GetBufferPointer()):"");return SUCCEEDED(hr);}
}
bool Initialize(ID3D12Device* d,unsigned contexts,LogFn log){
 if(!d||contexts<1||contexts>16)return false;device=d;count=contexts;print=log;
 D3D12_DESCRIPTOR_RANGE range{};range.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;range.NumDescriptors=1;range.OffsetInDescriptorsFromTableStart=0;
 D3D12_ROOT_PARAMETER rp[2]{};rp[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;rp[0].DescriptorTable={1,&range};rp[0].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;rp[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;rp[1].Constants={0,0,24};rp[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
 D3D12_STATIC_SAMPLER_DESC sampler{};sampler.Filter=D3D12_FILTER_MIN_MAG_MIP_LINEAR;sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sampler.MaxLOD=D3D12_FLOAT32_MAX;sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_ALWAYS;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
 D3D12_ROOT_SIGNATURE_DESC sig{};sig.NumParameters=2;sig.pParameters=rp;sig.NumStaticSamplers=1;sig.pStaticSamplers=&sampler;ComPtr<ID3DBlob> serialized,errors;
 auto hr=D3D12SerializeRootSignature(&sig,D3D_ROOT_SIGNATURE_VERSION_1,&serialized,&errors);if(FAILED(hr))return false;
 if(FAILED(device->CreateRootSignature(0,serialized->GetBufferPointer(),serialized->GetBufferSize(),IID_PPV_ARGS(&root))))return false;
 ComPtr<ID3DBlob> vs,ps;if(!compiled("VS","vs_5_0",vs)||!compiled("PS","ps_5_0",ps))return false;
 D3D12_GRAPHICS_PIPELINE_STATE_DESC state{};state.pRootSignature=root.Get();state.VS={vs->GetBufferPointer(),vs->GetBufferSize()};state.PS={ps->GetBufferPointer(),ps->GetBufferSize()};state.SampleMask=UINT_MAX;
 auto& blend=state.BlendState.RenderTarget[0];blend.SrcBlend=D3D12_BLEND_ONE;blend.DestBlend=D3D12_BLEND_ZERO;blend.BlendOp=D3D12_BLEND_OP_ADD;blend.SrcBlendAlpha=D3D12_BLEND_ONE;blend.DestBlendAlpha=D3D12_BLEND_ZERO;blend.BlendOpAlpha=D3D12_BLEND_OP_ADD;blend.LogicOp=D3D12_LOGIC_OP_NOOP;blend.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
 state.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;state.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;state.RasterizerState.DepthClipEnable=TRUE;state.DepthStencilState.DepthEnable=FALSE;state.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;state.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_ALWAYS;
 state.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;state.NumRenderTargets=1;state.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;state.SampleDesc.Count=1;
 hr=device->CreateGraphicsPipelineState(&state,IID_PPV_ARGS(&pipeline));if(FAILED(hr)){if(print)print("COMPOSE75 pipeline hr=%lx",hr);return false;}
 D3D12_DESCRIPTOR_HEAP_DESC heap{};heap.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;heap.NumDescriptors=count;heap.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;if(FAILED(device->CreateDescriptorHeap(&heap,IID_PPV_ARGS(&resources))))return false;heap.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;heap.NumDescriptors=count*2;heap.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_NONE;if(FAILED(device->CreateDescriptorHeap(&heap,IID_PPV_ARGS(&rtvs))))return false;
 srvStride=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);rtvStride=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);return true;
}
bool Record(ID3D12GraphicsCommandList* list,ID3D12Resource* source,ID3D12Resource* target,unsigned context,const Tracking75::Metadata& md,bool cross){
 if(!list||!source||!target||context>=count)return false;auto s=source->GetDesc(),t=target->GetDesc();if(s.DepthOrArraySize!=2||t.DepthOrArraySize!=2||s.SampleDesc.Count!=1||t.SampleDesc.Count!=1||s.Format!=DXGI_FORMAT_R8G8B8A8_UNORM)return false;
 ProjectionMap75::Constants constants[2]{};for(unsigned e=0;e<2;++e)if(!ProjectionMap75::Build(md,e,unsigned(s.Width),s.Height,cross,constants[e]))return false;
 auto cpu=resources->GetCPUDescriptorHandleForHeapStart();cpu.ptr+=context*srvStride;auto gpu=resources->GetGPUDescriptorHandleForHeapStart();gpu.ptr+=context*srvStride;
 D3D12_SHADER_RESOURCE_VIEW_DESC view{};view.Format=DXGI_FORMAT_R8G8B8A8_UNORM;view.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2DARRAY;view.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;view.Texture2DArray.MipLevels=1;view.Texture2DArray.ArraySize=2;device->CreateShaderResourceView(source,&view,cpu);
 auto rtv=rtvs->GetCPUDescriptorHandleForHeapStart();rtv.ptr+=context*2*rtvStride;for(unsigned e=0;e<2;++e){D3D12_RENDER_TARGET_VIEW_DESC v{};v.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;v.ViewDimension=D3D12_RTV_DIMENSION_TEXTURE2DARRAY;v.Texture2DArray.FirstArraySlice=e;v.Texture2DArray.ArraySize=1;auto h=rtv;h.ptr+=e*rtvStride;device->CreateRenderTargetView(target,&v,h);}
 D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition={source,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE};list->ResourceBarrier(1,&b);
 list->SetPipelineState(pipeline.Get());list->SetGraphicsRootSignature(root.Get());ID3D12DescriptorHeap* heaps[]={resources.Get()};list->SetDescriptorHeaps(1,heaps);list->SetGraphicsRootDescriptorTable(0,gpu);D3D12_VIEWPORT viewport{0,0,float(t.Width),float(t.Height),0,1};D3D12_RECT scissor{0,0,LONG(t.Width),LONG(t.Height)};list->RSSetViewports(1,&viewport);list->RSSetScissorRects(1,&scissor);list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 for(unsigned e=0;e<2;++e){auto h=rtv;h.ptr+=e*rtvStride;list->OMSetRenderTargets(1,&h,FALSE,nullptr);list->SetGraphicsRoot32BitConstants(1,24,&constants[e],0);list->DrawInstanced(3,1,0,0);}
 std::swap(b.Transition.StateBefore,b.Transition.StateAfter);list->ResourceBarrier(1,&b);return true;
}
}
