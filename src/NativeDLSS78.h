#pragma once
#include "Streamline15Bridge78.h"
#include <cstdint>
namespace NativeDLSS78 {
using LogFn=void(*)(const char*,...);
using PrepareFn=bool(*)(void*,void*,void*);
bool Initialize(uintptr_t,LogFn);
bool Activate();
void Restore();
bool Prepare(void* nativeState,void* data,void* context,PrepareFn);
void Summary();
}
