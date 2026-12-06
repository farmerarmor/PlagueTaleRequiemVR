#pragma once
#include "OpenXR78.h"
namespace RequiemXR {
void ConfigurePerformance(const wchar_t* directory);
bool EventWakeEnabled();
bool WaitClaimFrame(unsigned timeoutMS);
}
