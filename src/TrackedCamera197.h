#pragma once
#include "TrackedCamera78.h"
namespace TrackedCamera {
// Return a private copy for the one native character-control caller. Never edit
// the shared camera, its inverse, culling records, entity or rendered eye poses.
bool CharacterHeading(void* viewport,const Tracking65::Matrix* actual,Tracking65::Matrix& out);
}
