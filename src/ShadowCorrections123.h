#pragma once
#include <windows.h>
#include <d3d12.h>
#include <cstdint>
namespace ShadowCorrections123 {
using LogFn=void(*)(const char*,...);
using DispatchFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,UINT,UINT,UINT);
using PipelineFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,ID3D12PipelineState*);
bool Initialize(ID3D12Device*,LogFn);
void Reset(ID3D12GraphicsCommandList*,ID3D12PipelineState*);
void Forget(ID3D12GraphicsCommandList*);
void Root(ID3D12GraphicsCommandList*,ID3D12RootSignature*);
void Pipeline(ID3D12GraphicsCommandList*,ID3D12PipelineState*);
void Bind(ID3D12GraphicsCommandList*,unsigned,void*,bool);
void SelectBytecode(ID3D12GraphicsCommandList*,const void*,size_t,bool);
void Dispatch(ID3D12GraphicsCommandList*,UINT,UINT,UINT,DispatchFn,PipelineFn);
void Poll();
ID3D12PipelineState* CreateReplacement(ID3D12RootSignature*,unsigned kind=1);
}
