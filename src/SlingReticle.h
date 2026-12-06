#pragma once

#include <cstdint>

namespace SlingReticle {
using LogFn = void(*)(const char*, ...);
bool Initialize(uintptr_t imageBase, LogFn log);
void Active(bool trackedGameplay);
}
