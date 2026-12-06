#pragma once
#include <d3d12.h>
#include <cstdint>
namespace StereoSync {
using LogFn=void(*)(const char*,...);
using ExecuteFn=void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*,UINT,ID3D12CommandList* const*);
using FenceFn=HRESULT(STDMETHODCALLTYPE*)(ID3D12CommandQueue*,ID3D12Fence*,UINT64);
struct Stats {uint64_t pairs{},sealed{},retired{},rightWaits{},rightSignals{},taggedSubmits{},failures{};unsigned gates{},epochs{},tags{};};
bool Initialize(ID3D12Device*,LogFn);
bool Begin(uint64_t frame);
void SetEye(int);
void End();
void Tag(ID3D12CommandList*);
void Reset(ID3D12CommandList*);
HRESULT Wait(ID3D12CommandQueue*,ID3D12Fence*,UINT64,FenceFn);
void Execute(ID3D12CommandQueue*,UINT,ID3D12CommandList* const*,ExecuteFn);
HRESULT Signal(ID3D12CommandQueue*,ID3D12Fence*,UINT64,FenceFn);
bool Poll();
bool Healthy();
bool Drained();
Stats GetStats();
void Abort(const char* reason);
}
