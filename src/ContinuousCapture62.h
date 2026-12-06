#pragma once
#include "D3D12Capture.h"
namespace Capture {bool BeginFrame(uint64_t);bool Healthy();bool Drained();void Abort();bool ResultsSucceeded();}
