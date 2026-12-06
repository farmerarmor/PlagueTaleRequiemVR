#pragma once
#include <d3d12.h>
#include <cstdint>
namespace Mist204 {
using LogFn=void(*)(const char*,...);
void Initialize(uintptr_t,const wchar_t*,LogFn);
void Poll();
void Native(ID3D12GraphicsCommandList*,unsigned,void*,void*);
void Viewports(ID3D12GraphicsCommandList*,UINT,const D3D12_VIEWPORT*);
void Scissors(ID3D12GraphicsCommandList*,UINT,const D3D12_RECT*);
void Reset(ID3D12GraphicsCommandList*);
void Forget(ID3D12GraphicsCommandList*);
bool Suppress(ID3D12GraphicsCommandList*);
void Stop();
}
