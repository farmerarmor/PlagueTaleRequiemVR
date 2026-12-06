#pragma once
#include <windows.h>
#include <d3d12.h>
#include "ProjectionMap75.h"
namespace Hud137 {
using LogFn=void(*)(const char*,...);
using ViewportFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,UINT,const D3D12_VIEWPORT*);
using ScissorFn=void(STDMETHODCALLTYPE*)(ID3D12GraphicsCommandList*,UINT,const D3D12_RECT*);
bool Initialize(uintptr_t,const wchar_t*,LogFn);
void Reset(ID3D12GraphicsCommandList*);void Forget(ID3D12GraphicsCommandList*);
void Native(ID3D12GraphicsCommandList*,unsigned,void*,void*);
void Viewports(ID3D12GraphicsCommandList*,UINT,const D3D12_VIEWPORT*);
void Scissors(ID3D12GraphicsCommandList*,UINT,const D3D12_RECT*);
bool Before(ID3D12GraphicsCommandList*,const Tracking75::Metadata&,int,unsigned,unsigned,ViewportFn,ScissorFn);
void After(ID3D12GraphicsCommandList*,ViewportFn,ScissorFn);
void Poll();
}
