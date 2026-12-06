#pragma once
#include "TrackingMath65.h"
namespace FirstPersonMath187 {
// Keep the native aim orientation. Only the base origin moves to the player.
inline bool Anchor(const Tracking65::Matrix& native,const Tracking65::Matrix& player,
                   float height,float forward,float side,Tracking65::Matrix& out){
 using namespace Tracking65;
 if(!rigid(native)||!rigid(player)||!std::isfinite(height)||!std::isfinite(forward)||
    !std::isfinite(side)||height<.4f||height>2.2f||std::abs(forward)>.75f||std::abs(side)>.5f)return false;
 float fx=native.m[8],fz=native.m[10],length=std::hypot(fx,fz);
 if(length<.001f){fx=player.m[8];fz=player.m[10];length=std::hypot(fx,fz);}
 if(length<.001f)return false;
 fx/=length;fz/=length;out=native;
 out.m[12]=player.m[12]+forward*fx+side*fz;
 out.m[13]=player.m[13]+height;
 out.m[14]=player.m[14]+forward*fz-side*fx;
 return rigid(out);
}
}
