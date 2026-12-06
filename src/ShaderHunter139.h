#pragma once
#include <windows.h>
#include <d3d12.h>
#include <cstdint>
namespace Hunter {
using LogFn=void(*)(const char*,...);
bool Initialize(const wchar_t*,LogFn);
void Poll();
void Shutdown();
void Begin(uint64_t);
void Eye(int);
void End();
void Command(unsigned); // End1, previous2, next4, mark/toggle-held8, Home16
void Native(ID3D12GraphicsCommandList*,unsigned,void*);
void ActualCompute(ID3D12GraphicsCommandList*,const void*,size_t);
void Clear(ID3D12GraphicsCommandList*);
void Forget(ID3D12GraphicsCommandList*);
bool Suppress(ID3D12GraphicsCommandList*,bool);
bool Indirect(ID3D12GraphicsCommandList*);
void Bundle();
}
