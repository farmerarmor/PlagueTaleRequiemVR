#pragma once
#include "ProjectionMap75.h"
#include <cstdint>
namespace TrackedCamera {
using LogFn=void(*)(const char*,...);
using PrepareFn=void(*)(void*,bool,bool);
void Initialize(uintptr_t,LogFn);
using UpdateFn=void(*)(void*,void*);
void Update(void*,void*,UpdateFn);
void Stop();
void Audit(void*);
void Prepare(void*,bool,bool,PrepareFn);
void BeginPair();
bool ApplyEye(void* view,void* packet,int eye);
Tracking65::Vec EyeOffset(int eye);
Tracking75::Metadata Metadata();
}
