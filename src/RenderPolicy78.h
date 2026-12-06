#pragma once
#include "TrackingMath65.h"
#include <algorithm>
#include <cmath>
namespace RenderPolicy78 {
inline float VerticalFov(const Tracking65::Sample& s,float aspect){
 using namespace Tracking65;float h=0,v=0;if(!(aspect>.1f&&aspect<10))aspect=16.f/9.f;
 for(auto& e:s.eyes){const auto q=mul(conj(s.head.orientation),e.pose.orientation);
  for(float x:{e.fov.left,e.fov.right})for(float y:{e.fov.down,e.fov.up}){
   const auto ray=rotate(q,{std::tan(x),std::tan(y),-1});if(ray.z>=-.001f)continue;
   h=std::max(h,std::abs(ray.x/ray.z));v=std::max(v,std::abs(ray.y/ray.z));
  }}
 return 2*std::min(std::atan(std::max(v,h/aspect))+.03f,1.35f);
}
}
