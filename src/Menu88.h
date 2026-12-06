#pragma once
#include <cstdint>
namespace Menu88 {
using LogFn=void(*)(const char*,...);
bool Initialize(uintptr_t,LogFn);
// Called on the game's preparation thread, before camera preparation.
bool Refresh();
#ifdef REQUIEM_MENU_TESTING
bool TestQuery(bool&);
#endif
}
