#pragma once
#include <d3d12.h>
#include <cstddef>
namespace Grass195 {
using LogFn=void(*)(const char*,...);
void Initialize(const wchar_t* directory,LogFn);
void Poll();
void Native(ID3D12GraphicsCommandList*,unsigned stage,void* shader);
void Compute(ID3D12GraphicsCommandList*);
void Reset(ID3D12GraphicsCommandList*);
void Forget(ID3D12GraphicsCommandList*);
bool Suppress(ID3D12GraphicsCommandList*);
void Stop();
}
