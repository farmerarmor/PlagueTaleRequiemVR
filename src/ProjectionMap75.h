#pragma once
#include "TrackingMath65.h"
namespace Tracking75 {
struct Metadata {Tracking65::Sample sample;bool projection{};Tracking65::Eye rendered[2];};
}
namespace ProjectionMap75 {
using namespace Tracking65;
struct Constants {float output[4],input[4],axis[3][4],details[4];};
static_assert(sizeof(Constants)==96);
inline bool Build(const Tracking75::Metadata& md,unsigned eye,unsigned width,unsigned height,bool cross,Constants& c){
 if(eye>1||!md.projection||!md.sample.valid||!width||!height)return false;
 auto src=md.rendered[eye],dst=md.sample.eyes[eye];float in[]={std::tan(src.fov.left),std::tan(src.fov.right),std::tan(src.fov.up),std::tan(src.fov.down)};float out[]={std::tan(dst.fov.left),std::tan(dst.fov.right),std::tan(dst.fov.up),std::tan(dst.fov.down)};
 for(unsigned k=0;k<4;++k){if(!std::isfinite(in[k])||!std::isfinite(out[k]))return false;c.input[k]=in[k];c.output[k]=out[k];}
 if(!(in[1]-in[0]>.01f&&in[2]-in[3]>.01f&&out[1]-out[0]>.01f&&out[2]-out[3]>.01f))return false;
 auto q=mul(conj(src.pose.orientation),dst.pose.orientation);Vec axes[]={{1,0,0},{0,1,0},{0,0,1}};
 for(unsigned k=0;k<3;++k){auto v=rotate(q,axes[k]);c.axis[k][0]=v.x;c.axis[k][1]=v.y;c.axis[k][2]=v.z;c.axis[k][3]=0;}
 c.details[0]=float(width);c.details[1]=float(height);c.details[2]=float(eye);c.details[3]=cross?1.f:0.f;return true;
}
inline bool SourceUV(const Constants& c,float u,float v,float& x,float& y){Vec ray{c.output[0]+(c.output[1]-c.output[0])*u,c.output[2]+(c.output[3]-c.output[2])*v,-1};Vec s{};float* a=&s.x;for(unsigned k=0;k<3;++k)a[k]=c.axis[0][k]*ray.x+c.axis[1][k]*ray.y+c.axis[2][k]*ray.z;if(s.z>=-1e-6f)return false;x=(s.x/-s.z-c.input[0])/(c.input[1]-c.input[0]);y=(c.input[2]-s.y/-s.z)/(c.input[2]-c.input[3]);return std::isfinite(x)&&std::isfinite(y);}
}
