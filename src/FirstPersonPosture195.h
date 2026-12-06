#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace FirstPersonPosture195 {
// Posture follows native IsCrouch (Player_G virtual +5b8 -> byte3420).
// Smooth only the posture transition; root movement and physical HMD lean stay exact.
struct State {
 uintptr_t actor{};uint64_t time{};float blend{};bool valid{};
 void Reset(){*this={};}
 float Height(uintptr_t who,bool crouched,float standing,float low,uint64_t now){
  float target=crouched?1.f:0.f;
  if(!valid||actor!=who){actor=who;blend=target;time=now;valid=true;}
  else{auto step=std::min(uint64_t(100),now>=time?now-time:0)/180.f;
   blend+=std::clamp(target-blend,-step,step);time=now;}
  return standing+(low-standing)*blend;
 }
};
}
