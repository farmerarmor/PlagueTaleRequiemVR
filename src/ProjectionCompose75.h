#pragma once
#include <d3d12.h>
#include "ProjectionMap75.h"
namespace ProjectionCompose75 {
using LogFn=void(*)(const char*,...);
bool Initialize(ID3D12Device*,unsigned contexts,LogFn);
// Source COMMON on entry/exit. Target RENDER_TARGET on entry/exit.
// Caller waits for this context's previous GPU work before calling again.
bool Record(ID3D12GraphicsCommandList*,ID3D12Resource* source,ID3D12Resource* target,unsigned context,const Tracking75::Metadata&,bool cross);
}
