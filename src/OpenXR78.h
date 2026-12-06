#pragma once
#include <d3d12.h>
#include <cstdint>
#include "TrackingMath65.h"
namespace RequiemXR {
using LogFn=void(*)(const char*,...);
bool Initialize(ID3D12Device*,LogFn);
bool Start();
bool Latest(Tracking65::Sample&);
void Stop();
bool Stopped();
bool ClaimFrame();
bool ProjectionEnabled();
void AutomaticScreen(bool);
bool RecommendedEye(unsigned&,unsigned&);
bool TakeRecenter();
bool Running();
uint64_t SubmittedPairs();
}
