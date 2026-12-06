#pragma once
#include "FirstPersonGraph195.h"
#include <cstdint>
namespace FirstPersonBody195 {
using LogFn=void(*)(const char*,...);
bool Initialize(uintptr_t game,LogFn);
void Apply(const FirstPersonGraph195::Player*,bool showBody,bool hideHead);
void Restore();
void RestoreNativeOnly();
void Stop();
void Poll();
// Private validation entry; not exported by the game DLL.
void TestSetup(uintptr_t game,void* trampoline=nullptr,void* skip=nullptr);
}
extern "C" {
extern uintptr_t FirstPersonHeadNode195;
extern void* FirstPersonHeadOriginal195;
extern void* FirstPersonHeadSkip195;
void FirstPersonHeadGuard195();
bool FirstPersonShouldHideHead195(void* packet,void* skel,void* mesh,void* meshData);
}
