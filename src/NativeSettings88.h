#pragma once
#include <cstdint>
namespace NativeSettings88 {using LogFn=void(*)(const char*,...);bool Initialize(uintptr_t,LogFn);void Active(bool);void Frame(void*);bool DLSS();bool Restored();bool ExpectedSize(unsigned&,unsigned&);}
