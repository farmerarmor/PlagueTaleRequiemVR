#pragma once
#include "TrackingMath65.h"
#include <cstdint>
namespace FirstPerson195 {
using LogFn=void(*)(const char*,...);
bool Initialize(uintptr_t game,const wchar_t* directory,LogFn);
void Frame(bool gameplay);
void Stop();
Tracking65::Matrix ViewBase(void* cameraNode,const Tracking65::Matrix& native);
#ifdef REQUIEM_FIRST_PERSON_TESTING
void TestClock(uint64_t now);
void TestSettings(bool enabled,bool gameplay,float height=1.5f,float forward=.18f,float side=0.f);
#endif
}
